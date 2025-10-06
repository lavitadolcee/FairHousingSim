#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "candidate.h"
#include "apartment.h"
#include "utils.h"
#include "lottery.h"
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <io.h>
#ifdef _WIN32
#define strcasecmp _stricmp
#endif
#ifdef _WIN32
#define strtok_r strtok_s
#endif
#define LINE_LEN 512

int load_candidates_csv(const char* path, Candidate** out_ptr, size_t* out_count, FILE* issues_fp) {
    FILE* fp = fopen(path, "r");
    if (!fp) {
        fprintf(stderr, "Failed to open %s\n", path);
        return 0;
    }

    char line[LINE_LEN];
    fgets(line, LINE_LEN, fp); // Skip header

    size_t cap = 16, count = 0;
    Candidate* arr = malloc(cap * sizeof(Candidate));
    if (!arr) {
        fclose(fp);
        return 0;
    }

    while (fgets(line, LINE_LEN, fp)) {
        trim_inplace(line);
        if (line[0] == '\0') continue;

        char* tokens[8];
        size_t idx = 0;
        char* tok = strtok(line, ",");
        while (tok && idx < 8) {
            trim_inplace(tok);
            tokens[idx++] = tok;
            tok = strtok(NULL, ",");
        }
        if (idx < 8) {
            if (issues_fp) fprintf(issues_fp, "Invalid line: %s\n", line);
            continue;
        }

        Candidate c = { 0 };
        c.id = atoi(tokens[0]);
        // tokens[1] = name, לא נשמר כרגע כי אין שדה name ב־struct
        c.city = parse_city_name(tokens[2]);
        if (c.city == CITY_INVALID) {
            if (issues_fp) fprintf(issues_fp, "Skipping candidate %d: Unknown city %s\n",
                c.id, tokens[2]);
            continue;
        }
        c.arrival_time = atof(tokens[3]);
        c.duration = atof(tokens[4]);
        c.desired_rooms = atoi(tokens[5]);
        c.max_price = atoi(tokens[6]);
        c.allow_other_cities = atoi(tokens[7]);

        c.state = CAND_WAITING;
        c.reason = REASON_NONE;
        c.allocated_apartment_id = -1;

        if (count >= cap) {
            cap *= 2;
            Candidate* temp = realloc(arr, cap * sizeof(Candidate));
            if (!temp) {
                free(arr);
                fclose(fp);
                return 0;
            }
            arr = temp;
        }

        arr[count++] = c;

    }

    fclose(fp);
    *out_ptr = arr;
    *out_count = count;
    return 1;
}