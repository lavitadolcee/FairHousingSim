#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>  

#include "apartment.h"
#include "utils.h"
#include "candidate.h"
static const char* CITY_NAMES[] = {
    "Tel Aviv",
    "Jerusalem",
    "Haifa",
    "Beer Sheva",
    "Netanya"
};
CityId parse_city_name(const char* name) {
    if (!name) return -1;

    char trimmed[100];
    size_t j = 0;
    for (size_t i = 0; name[i] != '\0' && j < sizeof(trimmed) - 1; ++i) {
        if (!isspace((unsigned char)name[i])) {
            trimmed[j++] = tolower((unsigned char)name[i]);
        }
    }
    trimmed[j] = '\0';

    for (int i = 0; i < CITY__COUNT; ++i) {
        char lowered[100];
        j = 0;
        for (size_t k = 0; CITY_NAMES[i][k] != '\0' && j < sizeof(lowered) - 1; ++k) {
            if (!isspace((unsigned char)CITY_NAMES[i][k])) {
                lowered[j++] = tolower((unsigned char)CITY_NAMES[i][k]);
            }
        }
        lowered[j] = '\0';

        if (strcmp(trimmed, lowered) == 0) {
            return (CityId)i;
        }
    }

    return CITY_INVALID;
}
int compare_apartments_by_city(const void* a, const void* b) {
    const Apartment* ap1 = (const Apartment*)a;
    const Apartment* ap2 = (const Apartment*)b;
    return ap1->city - ap2->city;
}
void compute_city_ranges(const Apartment* apts, size_t n, Range ranges[CITY__COUNT]) {
    for (int i = 0; i < CITY__COUNT; ++i) {
        ranges[i].start = 0;
        ranges[i].count = 0;
    }

    if (!apts || n == 0) return;

    CityId current = apts[0].city;
    size_t start = 0;

    for (size_t i = 1; i < n; ++i) {
        if (apts[i].city != current) {
            ranges[current].start = start;
            ranges[current].count = i - start;
            start = i;
            current = apts[i].city;
        }
    }
    ranges[current].start = start;
    ranges[current].count = n - start;
}
int load_apartments_csv(const char* path, Apartment** out_ptr, size_t* out_count, FILE* issues_fp) {
    FILE* fp = fopen(path, "r");
    if (!fp) {
        if (issues_fp) fprintf(issues_fp, "Failed to open apartment file: %s\n", path);
        return 0;
    }

    char line[512];
    Apartment* apts = NULL;
    size_t count = 0, cap = 0;

    while (fgets(line, sizeof(line), fp)) {
        char* token;
        int id, rooms;
        double price;
        char city_str[100];

        token = strtok(line, ",");
        if (!token) continue;
        trim_inplace(token);
        id = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        trim_inplace(token);
        strncpy(city_str, token, sizeof(city_str));
        city_str[sizeof(city_str) - 1] = '\0';
        CityId city = parse_city_name(city_str);
        if (city == CITY_INVALID) {
            if (issues_fp) fprintf(issues_fp, "Unknown city: %s\n", city_str);
            continue;
        }

        token = strtok(NULL, ",");
        if (!token) continue;
        trim_inplace(token);
        rooms = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        trim_inplace(token);
        price = atof(token);

        if (count >= cap) {
            cap = cap ? cap * 2 : 16;
            Apartment* tmp = realloc(apts, cap * sizeof(Apartment));
            if (!tmp) {
                if (issues_fp) fprintf(issues_fp, "Memory allocation failed\n");
                free(apts);
                fclose(fp);
                return 0;
            }
            apts = tmp;
        }

        apts[count].id = id;
        apts[count].city = city;
        apts[count].rooms = rooms;
        apts[count].price = price;
        apts[count].allocated = 0;
        count++;
    }

    fclose(fp);
    *out_ptr = apts;
    *out_count = count;
    return 1;
}
bool try_allocate(Candidate* cand, Apartment* apts, const Range* ranges) {
    if (!cand || !apts || !ranges) return false;

    CityId pc = cand->city;
    Range r = ranges[pc];

  

    if (r.count == 0) {
        cand->reason = REASON_NO_STOCK_IN_CITY;
        cand->state = CAND_REJECTED;
        return false;
    }

    bool found_room = false;
    bool found_price = false;
    bool found_allocated = false;

    for (size_t i = r.start; i < r.start + r.count; ++i) {
        Apartment* apt = &apts[i];

       
        // בדיקה לפי חדרים
        if (apt->rooms == cand->desired_rooms) {
            found_room = true;

            // בדיקה לפי מחיר
            if (apt->price <= cand->max_price) {
                found_price = true;

                if (!apt->allocated) {
                    // --- הקצאה ---
                    cand->allocated_apartment_id = apt->id;
                    cand->state = CAND_ALLOCATED;
                    cand->reason = REASON_NONE;
                    apt->allocated = 1;

                    return true;
                }
                else {
                    found_allocated = true;
                }
            }
        }
    }

    // --- קביעת סיבה אם לא הצלחנו להקצות ---
    if (!found_room) {
        cand->reason = REASON_ROOMS_MISMATCH;
    }
    else if (!found_price) {
        cand->reason = REASON_PRICE_OVER_BUDGET;
    }
    else if (found_allocated) {
        cand->reason = REASON_ALL_APTS_ALLOCATED;
    }
    else {
        cand->reason = REASON_NONE;  // fallback למקרה לא צפוי
    }

    cand->state = CAND_REJECTED;
    
    return false;
}




