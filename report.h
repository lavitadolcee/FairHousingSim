#ifndef REPORT_H
#define REPORT_H

#include <stddef.h>   
#include "city.h"     

struct Candidate;
struct Apartment;
struct Range;

int write_allocation_summary_csv(const char* path,const struct Candidate* parts, size_t n_parts,const struct Apartment* apts, size_t n_apts);
int write_unmatched_report_txt(const char* path,const struct Apartment* apts, size_t n_apts,const struct Range ranges[CITY__COUNT],const struct Candidate* parts, size_t n_parts);
int write_city_stats_csv(const char* path,const struct Apartment* apts, size_t n_apts,const struct Range ranges[CITY__COUNT],const struct Candidate* parts, size_t n_parts);
int write_all_reports(const char* folder_path,const struct Candidate* parts, size_t n_parts,const struct Apartment* apts, size_t n_apts,const struct Range ranges[CITY__COUNT]);
int write_issue_matrix_csv(const char* path,const struct Candidate* parts, size_t n_parts);
int write_issue_by_city_csv(const char* path,const struct Candidate* parts, size_t n_parts);
int write_all_reports(const char* folder_path,const struct Candidate* parts, size_t n_parts,const struct Apartment* apts, size_t n_apts,const struct Range ranges[CITY__COUNT]);

#endif