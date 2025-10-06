#ifndef CANDIDATE_H
#define CANDIDATE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include "city.h"  
struct Apartment;
struct Range;
typedef enum {
    REASON_NONE = 0,
    REASON_NO_STOCK_IN_CITY,
    REASON_CROSS_CITY_NOT_ALLOWED,
    REASON_PRICE_OVER_BUDGET,
    REASON_ROOMS_MISMATCH,
    REASON_ALL_APTS_ALLOCATED,
    REASON_TIE_LOST,        
    REASON__COUNT          
} UnallocReason;
typedef enum {
    CAND_WAITING = 0,
    CAND_ALLOCATED,
    CAND_REJECTED
} CandidateState;
typedef struct {
    int id;
    int score;
    CityId city;
    int desired_rooms;
    int max_price;
    int allow_other_cities;
    CandidateState state;
    UnallocReason reason;           // נשאר ערך יחיד, לא bitmask
    int allocated_apartment_id;
    double arrival_time;
    double start_time;
    double end_time;
    double duration;
} Candidate;
int load_candidates_csv(const char* path, Candidate** out_ptr, size_t* out_count, FILE* issues_fp);
#endif