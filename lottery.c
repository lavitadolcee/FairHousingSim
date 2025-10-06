#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <windows.h> 

#include "lottery.h"
#include "apartment.h"
#include "candidate.h"
#include "utils.h"

#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[95m"
#define CYAN "\033[36m"
#define WHITE "\033[37m"
#define RESET "\033[0m"

typedef enum { TELLER_IDLE, TELLER_BUSY } TellerStatus;
typedef struct {
    int id;
    TellerStatus status;
    int current_cand_idx;
    double busy_until;
    double total_busy_time;
    int customers_served_count;
} Teller;
typedef struct QNode {
    int cand_idx;
    struct QNode* next;
} QNode;
typedef struct {
    QNode* front;
    QNode* rear;
    int size;
} Queue;
void enqueue(Queue* q, int cand_idx) {
    QNode* n = malloc(sizeof(QNode));
    n->cand_idx = cand_idx;
    n->next = NULL;
    if (!q->rear) q->front = n;
    else q->rear->next = n;
    q->rear = n;
    q->size++;
}
int dequeue(Queue* q) {
    if (!q->front) return -1;
    QNode* n = q->front;
    int cand_idx = n->cand_idx;
    q->front = n->next;
    if (!q->front) q->rear = NULL;
    free(n);
    q->size--;
    return cand_idx;
}
void queue_init(Queue* q) {
    q->front = q->rear = NULL;
    q->size = 0;
}
int queue_is_empty(const Queue* q) {
    return q->size == 0;
}
void queue_free(Queue* q) {
    while (!queue_is_empty(q)) dequeue(q);
}
static int g_seq = 0;
EventPQ pq_init() {
    EventPQ pq = { NULL, 0, 0 };
    return pq;
}
bool pq_is_empty(const EventPQ* pq) {
    return pq->n == 0;
}
Event pq_pop(EventPQ* pq) {
    Event out = pq->a[0];
    Event last = pq->a[--pq->n];
    size_t i = 0;
    while (1) {
        size_t l = 2 * i + 1;
        size_t r = 2 * i + 2;
        size_t smallest = i;

        if (l < pq->n &&
            (pq->a[l].time < last.time ||
                (pq->a[l].time == last.time && pq->a[l].seq < last.seq)))
            smallest = l;

        if (r < pq->n &&
            (pq->a[r].time < pq->a[smallest].time ||
                (pq->a[r].time == pq->a[smallest].time && pq->a[r].seq < pq->a[smallest].seq)))
            smallest = r;

        if (smallest == i) break;

        pq->a[i] = pq->a[smallest];
        i = smallest;
    }

    pq->a[i] = last;
    return out;
}
void pq_push(EventPQ* pq, Event evt) {
    if (pq->n >= pq->cap) {
        pq->cap = pq->cap ? pq->cap * 2 : 64;
        pq->a = realloc(pq->a, pq->cap * sizeof(Event));
        if (!pq->a) {
            fprintf(stderr, "Memory allocation failed in pq_push.\n");
            exit(1);
        }
    }

    size_t i = pq->n++;
    while (i > 0) {
        size_t parent = (i - 1) / 2;
        if (pq->a[parent].time < evt.time ||
            (pq->a[parent].time == evt.time && pq->a[parent].seq < evt.seq)) break;
        pq->a[i] = pq->a[parent];
        i = parent;
    }
    pq->a[i] = evt;
}
void pq_free(EventPQ* pq) {
    free(pq->a);
    pq->a = NULL;
    pq->n = pq->cap = 0;
}
int run_full_simulation(const char* cand_path, const char* apt_path, const char* report_folder)
{
    Candidate* candidates = NULL;
    Apartment* apartments = NULL;
    size_t n_cand = 0, n_apts = 0;

    printf("Loading candidates from %s...\n", cand_path);
    if (!load_candidates_csv(cand_path, &candidates, &n_cand, stderr)) {
        fprintf(stderr, "Failed to load candidates.\n");
        return -1;
    }

    printf("Loading apartments from %s...\n", apt_path);
    if (!load_apartments_csv(apt_path, &apartments, &n_apts, stderr)) {
        fprintf(stderr, "Failed to load apartments.\n");
        free(candidates);
        return -2;
    }

    printf("Sorting apartments by city...\n");
    qsort(apartments, n_apts, sizeof(Apartment), compare_apartments_by_city);

    Range city_ranges[CITY__COUNT];
    compute_city_ranges(apartments, n_apts, city_ranges);
    ensure_reports_folder(report_folder);
    printf("Running simulation...\n");
    run_simulation(candidates, n_cand, apartments, n_apts, city_ranges);

    printf("Writing reports...\n");
    if (write_all_reports(report_folder, candidates, n_cand, apartments, n_apts, city_ranges) != 0) {
        fprintf(stderr, "Warning: some reports could not be written.\n");
    }

    free(candidates);
    free(apartments);
    return 0;
}
double rand_exponential(double mean) {
    double u = (rand() + 1.0) / (RAND_MAX + 2.0);
    return -mean * log(u);
}
void log_event(FILE* logf, const char* color, const char* fmt, ...) {
    va_list args;

    // --- הדפסה למסך עם צבע ---
    va_start(args, fmt);
    printf("%s", color);          // צבע
    vprintf(fmt, args);           // הטקסט בפורמט
    printf("%s", RESET);          // החזרת צבע רגיל למסך
    va_end(args);

    // --- כתיבה לקובץ (נקי) ---
    if (logf) {
        va_start(args, fmt);      // להתחיל מחדש את הרשימה
        vfprintf(logf, fmt, args);
        va_end(args);
    }
}
void run_simulation(Candidate* cands, size_t cand_count,
    Apartment* apts, size_t apt_count,
    const Range* ranges) {
    srand((unsigned)time(NULL));

    int num_tellers = 2;
    double avg_interarrival_time = 2.0;
    double avg_service_time = 5.0;
    double max_sim_time = 60.0;
    int waited_count = 0;
    double area_under_queue = 0.0;
    double last_event_time = 0.0;
    int max_queue_length = 0;
    double max_wait_time = 0;

    int** reason_matrix = calloc(cand_count, sizeof(int*));
    if (!reason_matrix) {
        perror("calloc failed for reason_matrix");
        exit(1);
    }
    for (size_t i = 0; i < cand_count; i++) {
        reason_matrix[i] = calloc(REASON__COUNT, sizeof(int));
        if (!reason_matrix[i]) {
            perror("calloc failed for reason_matrix row");
            exit(1);
        }
    }

    Teller* tellers = calloc(num_tellers, sizeof(Teller));
    for (int i = 0; i < num_tellers; ++i) {
        tellers[i].id = i;
        tellers[i].status = 0;
        tellers[i].current_cand_idx = -1;
    }

    Queue q;
    queue_init(&q);

    EventPQ pq = pq_init();
    int allocated_count = 0, rejected_count = 0;
    double last_finish = 0.0;
    double total_wait_time = 0.0, total_service_time = 0.0;

    printf("\n=== Simulation Start ===\n");
    FILE* logf = fopen("events_log.txt", "w");
    if (!logf) {
        perror("Failed to open events_log.txt");
    }
    else {
        fprintf(logf, "=== EVENT LOG START ===\n");
        fprintf(logf, "Tellers: %d | avg_interarrival=%.2f | avg_service=%.2f\n\n",
            num_tellers, avg_interarrival_time, avg_service_time);
    }

    // Generate arrival events with random timing
    double t = 0.0;
    size_t i = 0;
    while (i < cand_count && t < max_sim_time) {
        t += rand_exponential(avg_interarrival_time);
        cands[i].arrival_time = t;
        cands[i].duration = rand_exponential(avg_service_time);
        Event e = { t, EVT_CANDIDATE_ARRIVAL, i, g_seq++ };
        pq_push(&pq, e);
        i++;
    }

    // ===== MAIN EVENT PROCESSING LOOP =====
    while (!pq_is_empty(&pq)) {
        Event e = pq_pop(&pq);
        double now = e.time;
        Candidate* cand = &cands[e.cand_idx];

        if (e.type == EVT_CANDIDATE_ARRIVAL) {
            log_event(logf, CYAN, "T=%.2f min | Candidate %d ARRIVED (service=%.2f)\n",
                now, cand->id, cand->duration);

            int teller_found = -1;
            for (int t = 0; t < num_tellers; ++t) {
                if (tellers[t].status == 0) {
                    teller_found = t;
                    break;
                }
            }

            if (teller_found >= 0) {
                tellers[teller_found].status = 1;
                tellers[teller_found].current_cand_idx = e.cand_idx;

                cand->start_time = now;
                cand->end_time = now + cand->duration;
                total_service_time += cand->duration;

                log_event(logf, BLUE,
                    "T=%.2f min | Candidate %d STARTS service at Teller %d\n",
                    cand->start_time, cand->id, teller_found);

                Event done = { cand->end_time, EVT_ALLOCATION_ATTEMPT,
                               e.cand_idx, g_seq++ };
                pq_push(&pq, done);
            }
            else {
                enqueue(&q, e.cand_idx);
                if (q.size > max_queue_length) max_queue_length = q.size;
                waited_count++;
                log_event(logf, YELLOW,
                    "T=%.2f min | Candidate %d QUEUED (queue length=%d)\n",
                    now, cand->id, q.size);
            }
        }
        else if (e.type == EVT_ALLOCATION_ATTEMPT) {
            Candidate* finished = &cands[e.cand_idx];
            log_event(logf, WHITE,
                "T=%.2f min | Candidate %d FINISHES service.\n",
                now, finished->id);

            // Try allocation
            if (try_allocate(finished, apts, ranges)) {
                allocated_count++;
                log_event(logf, GREEN, " -> ALLOCATED Apt #%d\n",
                    finished->allocated_apartment_id);
            }
            else {
                rejected_count++;
                finished->state = CAND_REJECTED;
                log_event(logf, RED, " -> REJECTED (%s)\n",
                    reason_str(finished->reason));
                if (finished->reason >= 0 && finished->reason < REASON__COUNT) {
                    reason_matrix[e.cand_idx][finished->reason] = 1;
                }
                else {
                    reason_matrix[e.cand_idx][REASON_UNKNOWN] = 1;
                }
            }
            double delta = now - last_event_time;
            area_under_queue += delta * q.size;
            last_event_time = now;
            int teller_id = -1;
            for (int t = 0; t < num_tellers; ++t) {
                if (tellers[t].current_cand_idx == e.cand_idx) {
                    teller_id = t;
                    break;
                }
            }

            if (teller_id >= 0) {
                double busy_time = finished->end_time - finished->start_time;
                tellers[teller_id].total_busy_time += busy_time;
                tellers[teller_id].customers_served_count++;

                // Free up the teller
                tellers[teller_id].status = 0;
                tellers[teller_id].current_cand_idx = -1;

                // Process next customer in queue if any
                if (!queue_is_empty(&q)) {
                    int next_cand_idx = dequeue(&q);
                    Candidate* next = &cands[next_cand_idx];

                    next->start_time = now;
                    next->end_time = now + next->duration;

                    double wait_time = next->start_time - next->arrival_time;
                    total_wait_time += wait_time;
                    if (wait_time > max_wait_time) {
                        max_wait_time = wait_time;
                    }

                    total_service_time += next->duration;

                    // Assign to the freed teller
                    tellers[teller_id].status = 1;
                    tellers[teller_id].current_cand_idx = next_cand_idx;

                    log_event(logf, BLUE, "T=%.2f min | Candidate %d TAKEN from queue -> Teller %d\n",
                        now, next->id, teller_id);

                    // Schedule completion event
                    Event done = { next->end_time, EVT_ALLOCATION_ATTEMPT, next_cand_idx, g_seq++ };
                    pq_push(&pq, done);
                }
            }

            if (now > last_finish) last_finish = now;
        }
    }
    // ===== END OF EVENT PROCESSING LOOP =====

    // Now do all the statistics and cleanup ONCE at the end:
    pq_free(&pq);

    log_event(logf, CYAN, "\n=== Simulation End ===\n");
    log_event(logf, CYAN, "# Simulation time is measured in minutes\n");

    log_event(logf, YELLOW, "\n=== Configuration ===\n");
    log_event(logf, WHITE,
        "Simulation Time: %.2f minutes\n"
        "Number of Tellers: %d\n"
        "Avg Inter-arrival Time: %.2f min\n"
        "Avg Service Time: %.2f min\n",
        max_sim_time, num_tellers,
        avg_interarrival_time, avg_service_time);

    printf("Allocated: %d | Rejected: %d | Total: %zu\n",
        allocated_count, rejected_count, cand_count);
    if (logf) {
        fprintf(logf, "Allocated: %d | Rejected: %d | Total: %zu\n",
            allocated_count, rejected_count, cand_count);
    }

    double avg_wait_time_per_cand = 0.0;
    if (cand_count > 0)
        avg_wait_time_per_cand = total_wait_time / cand_count;

    printf("Average Wait Time per Candidate: %.2f minutes\n", avg_wait_time_per_cand);

    double avg_queue_length = 0.0;
    if (last_finish > 0)
        avg_queue_length = area_under_queue / last_finish;

    log_event(logf, GREEN, "\n=== Queue Statistics ===\n");
    if (cand_count > 0) {
        double percent_waited = 100.0 * waited_count / cand_count;
        printf("Total Customers Waited: %d (%.2f%%)\n", waited_count, percent_waited);
    }
    else {
        printf("Total Customers Waited: 0 (0.00%%)\n");
    }

    log_event(logf, MAGENTA, "\n=== Customer Statistics ===\n");
    double avg_wait_time_queue = 0.0;
    if (waited_count > 0) {
        avg_wait_time_queue = total_wait_time / waited_count;
    }

    double avg_total_time = 0.0;
    if (cand_count > 0) {
        avg_total_time = (total_wait_time + total_service_time) / cand_count;
    }

    log_event(logf, WHITE,
        "Average Wait Time in Queue: %.2f minutes\n"
        "Maximum Wait Time in Queue:  %.2f minutes\n"
        "Average Total Time (Wait + Service): %.2f minutes\n",
        avg_wait_time_queue, max_wait_time, avg_total_time);

    log_event(logf, BLUE, "\n=== Teller Utilization ===\n");
    for (int t = 0; t < num_tellers; ++t) {
        double utilization = (last_finish > 0)
            ? (tellers[t].total_busy_time / last_finish) * 100.0
            : 0.0;

        printf("Teller %d: served %d | busy %.2f min (%.1f%% utilization)\n",
            t, tellers[t].customers_served_count,
            tellers[t].total_busy_time, utilization);
    }

    log_event(logf, MAGENTA, "\n=== Overall Performance ===\n");
    log_event(logf, WHITE, "Total Customers Served: %zu\n", cand_count);

    // Calculate rejection reasons
    int reason_counts[REASON__COUNT] = { 0 };
    for (size_t i = 0; i < cand_count; ++i) {
        if (reason_matrix[i] != NULL) {
            for (int r = 0; r < REASON__COUNT; ++r) {
                reason_counts[r] += reason_matrix[i][r];
            }
        }
    }
    write_issue_matrix("reasons.csv", reason_counts);

    log_event(logf, RED, "\n=== Unmet Demand by Reason ===\n");
    log_event(logf, WHITE, " - No apartments in city: %d\n", reason_counts[REASON_NO_STOCK_IN_CITY]);
    log_event(logf, WHITE, " - Cross-city not allowed: %d\n", reason_counts[REASON_CROSS_CITY_NOT_ALLOWED]);
    log_event(logf, WHITE, " - Price exceeds budget: %d\n", reason_counts[REASON_PRICE_OVER_BUDGET]);
    log_event(logf, WHITE, " - Room count mismatch: %d\n", reason_counts[REASON_ROOMS_MISMATCH]);
    log_event(logf, WHITE, " - All apartments allocated: %d\n", reason_counts[REASON_ALL_APTS_ALLOCATED]);
    log_event(logf, WHITE, " - Tie-break lost: %d\n", reason_counts[REASON_TIE_LOST]);

    // Cleanup
    for (size_t i = 0; i < cand_count; ++i) {
        free(reason_matrix[i]);
    }
    free(reason_matrix);
    free(tellers);

    if (logf) {
        fprintf(logf, "=== EVENT LOG END ===\n");
        fclose(logf);
    }

    printf("\nFull event log saved to events_log.txt\n");
}