#include <stdio.h>
#include <time.h>
#include <conio.h>
#include "utils.h"
#include <stdlib.h>
#include "candidate.h"
#define MAX_LEN 50
void clearScreen() {
#ifdef _WIN32
    system("cls"); // Clear screen for Windows
#else
    system("clear"); // Clear screen for Unix/Linux
#endif
}
static const char* CITY_NAMES[] = {
    "Tel Aviv", "Jerusalem", "Haifa", "Beer Sheva", "Netanya"
};
const char* reason_str(UnallocReason reason) {
    switch (reason) {
    case REASON_NONE:                  return "None";
    case REASON_NO_STOCK_IN_CITY:      return "No apartments available in city";
    case REASON_CROSS_CITY_NOT_ALLOWED:return "Cross-city allocation not allowed";
    case REASON_PRICE_OVER_BUDGET:     return "Price exceeds budget";
    case REASON_ROOMS_MISMATCH:        return "Room count does not match";
    case REASON_ALL_APTS_ALLOCATED:    return "All apartments are already taken";
    case REASON_TIE_LOST:              return "Tie-break lost";
    default:                           return "Unknown reason";
    }
}
void trim_inplace(char* s) {
    if (!s) return;
    char* end = s + strlen(s) - 1;
    while (end >= s && isspace((unsigned char)*end)) {
        *end = '\0';
        end--;
    }
    char* start = s;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != s) {
        memmove(s, start, strlen(start) + 1);
    }
}
