#ifndef LOTTERY_H
#define LOTTERY_H

#include <stddef.h>
#include "apartment.h"
#include "candidate.h"
typedef enum {
    EVT_CANDIDATE_ARRIVAL = 0,
    EVT_ALLOCATION_ATTEMPT = 1
} EventType;
typedef struct {
    double time;          
    EventType type;       
    int cand_idx;  
    int teller_id;
    unsigned long seq;    
} Event;
typedef struct {
    Event* a;             
    size_t n;            
    size_t cap;          
} EventPQ;
typedef struct {
    int num_tellers;           
    double max_sim_time;        
    double avg_interarrival; 
    double avg_service_time;  
} SimulationParams;
int run_full_simulation(const char* cand_path, const char* apt_path, const char* report_folder);
void run_simulation(Candidate* cands, size_t cand_count, Apartment* apts, size_t apt_count, const Range* ranges);

#endif