#include "report.h"
#include "candidate.h"
#include "apartment.h"
#include "utils.h"
#include "city.h"
#include <stdio.h>

static const Apartment* find_apartment_by_id(const Apartment* apts, size_t n, int id) {
    for (size_t i = 0; i < n; ++i) if (apts[i].id == id) return &apts[i];
    return NULL;
}

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

void ensure_reports_folder(const char* folder_path) {
#ifdef _WIN32
    _mkdir(folder_path); // Does not return an error if the folder already exists
#else
    mkdir(folder_path, 0777);
#endif
}

void write_issue_matrix(const char* path, const int counters[REASON__COUNT]) {
    FILE* f = fopen(path, "w");
    if (!f) return;

    fprintf(f, "reason,count\n");
    for (int i = 0; i < REASON__COUNT; ++i) {
        fprintf(f, "%s,%d\n", reason_str((UnallocReason)i), counters[i]);
    }
    fclose(f);
}
int write_issue_by_city_csv(const char* path,const Candidate* parts, size_t n_parts)
{
    if (!path || !parts) return -1;

    int matrix[REASON__COUNT][CITY__COUNT] = { 0 };
    for (size_t i = 0; i < n_parts; ++i) {
        const Candidate* p = &parts[i];
        if (p->allocated_apartment_id < 0) {
            UnallocReason r = p->reason;
            CityId c = p->city;
            if (r >= 0 && r < REASON__COUNT && c >= 0 && c < CITY__COUNT) {
                matrix[r][c]++;
            }
        }
    }

    FILE* f = fopen(path, "w");
    if (!f) return -2;
    fprintf(f, "reason");
    for (int c = 0; c < CITY__COUNT; ++c) {
        fprintf(f, ",%s", CITY_NAMES[c]);
    }
    fprintf(f, "\n");
    for (int r = 0; r < REASON__COUNT; ++r) {
        fprintf(f, "%s", reason_str((UnallocReason)r));
        for (int c = 0; c < CITY__COUNT; ++c) {
            fprintf(f, ",%d", matrix[r][c]);
        }
        fprintf(f, "\n");
    }

    fclose(f);
    return 0;
}
int write_allocation_summary_csv(const char* path,const Candidate* parts, size_t n_parts,const Apartment* apts, size_t n_apts)
{
    if (!path || !parts) return -1;

    FILE* f = fopen(path, "w");
    if (!f) return -2;

    fprintf(f, "participant_id,participant_city,apartment_id,apartment_city,rooms,price\n");

    for (size_t i = 0; i < n_parts; ++i) {
        const Candidate* p = &parts[i];
        const char* p_city = (p->city >= 0 && p->city < CITY__COUNT) ? CITY_NAMES[p->city] : "UNKNOWN";

        if (p->allocated_apartment_id >= 0) {
            const Apartment* a = find_apartment_by_id(apts, n_apts, p->allocated_apartment_id);
            const char* a_city = (a && a->city >= 0 && a->city < CITY__COUNT) ? CITY_NAMES[a->city] : "UNKNOWN";
            if (a) {
                fprintf(f, "%d,%s,%d,%s,%d,%d\n",
                    p->id, p_city, a->id, a_city, a->rooms, a->price);
            }
            else {
                // apartment id not found in the list (shouldn't happen, but handle it)
                fprintf(f, "%d,%s,%d,%s,%d,%d\n",
                    p->id, p_city, p->allocated_apartment_id, "UNKNOWN", -1, -1);
            }
        }
        else {
            // not allocated
            fprintf(f, "%d,%s,%d,%s,%d,%d\n",
                p->id, p_city, -1, "N/A", -1, -1);
        }
    }

    fclose(f);
    return 0;
}
int write_unmatched_report_txt(const char* path,const Apartment* apts, size_t n_apts,const Range ranges[CITY__COUNT],const Candidate* parts, size_t n_parts)
{
    if (!path || !apts || !parts) return -1;
    FILE* f = fopen(path, "w");
    if (!f) return -2;

    fprintf(f, "===== SIMULATION ISSUES REPORT =====\n\n");

    // דירות שלא הוקצו לפי עיר
    fprintf(f, "UNALLOCATED APARTMENTS BY CITY\n");
    fprintf(f, "---------------------------------\n");
    for (int c = 0; c < CITY__COUNT; ++c) {
        const Range r = ranges[c];
        size_t not_alloc = 0;

        for (size_t k = 0; k < r.count; ++k) {
            size_t i = r.start + k;
            if (i < n_apts && apts[i].allocated == 0) not_alloc++;
        }

        if (not_alloc > 0) {
            const char* cname = CITY_NAMES[c];
            fprintf(f, "- %s: %zu unallocated\n", cname, not_alloc);

            fprintf(f, "  IDs: ");
            size_t printed = 0;
            for (size_t k = 0; k < r.count && printed < 50; ++k) {
                size_t i = r.start + k;
                if (i < n_apts && apts[i].allocated == 0) {
                    fprintf(f, "%d ", apts[i].id);
                    printed++;
                }
            }
            if (not_alloc > 50) fprintf(f, "... (+%zu more)", not_alloc - 50);
            fprintf(f, "\n");
        }
    }
    fprintf(f, "\n");

    // מועמדים שלא הוקצו
    fprintf(f, "UNALLOCATED PARTICIPANTS\n");
    fprintf(f, "------------------------\n");
    size_t unalloc_parts = 0;
    for (size_t i = 0; i < n_parts; ++i) {
        if (parts[i].allocated_apartment_id < 0) unalloc_parts++;
    }
    fprintf(f, "Total: %zu\n", unalloc_parts);

    for (size_t i = 0; i < n_parts; ++i) {
        const Candidate* p = &parts[i];
        if (p->allocated_apartment_id < 0) {
            const char* cname = (p->city >= 0 && p->city < CITY__COUNT) ? CITY_NAMES[p->city] : "UNKNOWN";
            fprintf(f,
                "  participant_id=%d, pref_city=%s, desired_rooms=%d, max_price=%d, score=%d\n",
                p->id, cname, p->desired_rooms, p->max_price, p->score);
        }
    }

    fclose(f);
    return 0;
}
int write_city_stats_csv(const char* path,const Apartment* apts, size_t n_apts,const Range ranges[CITY__COUNT],const Candidate* parts, size_t n_parts)
{
    if (!path || !apts || !parts) return -1;
    FILE* f = fopen(path, "w");
    if (!f) return -2;

    // כותרת
    fprintf(f, "city,total_apartments,allocated_apartments,unallocated_apartments,participants_requested,participants_allocated,success_rate,avg_alloc_rooms,avg_alloc_price\n");

    for (int c = 0; c < CITY__COUNT; ++c) {
        const Range r = ranges[c];
        size_t total_apts = r.count;
        size_t allocated_apts = 0, unallocated_apts = 0;

        long long sum_rooms = 0, sum_price = 0;
        size_t count_alloc = 0;

        // סריקת דירות בעיר
        for (size_t k = 0; k < r.count; ++k) {
            size_t i = r.start + k;
            if (i >= n_apts) break;
            if (apts[i].allocated) {
                allocated_apts++;
                sum_rooms += apts[i].rooms;
                sum_price += apts[i].price;
                count_alloc++;
            }
            else {
                unallocated_apts++;
            }
        }

        // משתתפים שביקשו את העיר הזו
        size_t req = 0, got = 0;
        for (size_t i = 0; i < n_parts; ++i) {
            if (parts[i].city == (CityId)c) {
                req++;
                if (parts[i].allocated_apartment_id >= 0) got++;
            }
        }

        double success_rate = (req ? (100.0 * (double)got / (double)req) : 0.0);
        double avg_rooms = (count_alloc ? (double)sum_rooms / (double)count_alloc : 0.0);
        double avg_price = (count_alloc ? (double)sum_price / (double)count_alloc : 0.0);

        fprintf(f, "%s,%zu,%zu,%zu,%zu,%zu,%.2f,%.2f,%.2f\n",
            CITY_NAMES[c], total_apts, allocated_apts, unallocated_apts,
            req, got, success_rate, avg_rooms, avg_price);
    }

    fclose(f);
    return 0;
}
int write_all_reports(const char* folder_path,const Candidate* parts, size_t n_parts,const Apartment* apts, size_t n_apts,const Range ranges[CITY__COUNT])
{
    if (!folder_path || !parts || !apts || !ranges) return -1;
    char path1[512], path2[512], path3[512];
    snprintf(path1, sizeof(path1), "%s/alloc_summary.csv", folder_path);
    snprintf(path2, sizeof(path2), "%s/unmatched.txt", folder_path);
    snprintf(path3, sizeof(path3), "%s/city_stats.csv", folder_path);
    int r1 = write_allocation_summary_csv(path1, parts, n_parts, apts, n_apts);
    int r2 = write_unmatched_report_txt(path2, apts, n_apts, ranges, parts, n_parts);
    int r3 = write_city_stats_csv(path3, apts, n_apts, ranges, parts, n_parts);
    if (r1 < 0 || r2 < 0 || r3 < 0) {
        fprintf(stderr, "Error: Failed to write one or more reports.\n");
        return -2;
    }

    printf("Reports written successfully:\n");
    printf("  %s\n  %s\n  %s\n", path1, path2, path3);

    return 0;
}