#ifndef APARTMENT_H
#define APARTMENT_H
#include "city.h"  
#include "candidate.h" 
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h> 
typedef struct {
    size_t start;
    size_t count;
} Range;
typedef struct {
    int id;
    CityId city;
    int rooms;
    double price;
    int allocated;
} Apartment;
int compare_apartments_by_city(const void* a, const void* b);
void compute_city_ranges(const Apartment* apts, size_t n, Range ranges[CITY__COUNT]);
CityId parse_city_name(const char* name);
bool try_allocate(Candidate* cand, Apartment* apartments, const Range* ranges);
int load_apartments_csv(const char* path, Apartment** out_ptr, size_t* out_count, FILE* issues_fp);

#endif