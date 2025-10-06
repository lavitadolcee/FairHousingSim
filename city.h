#ifndef CITY_H
#define CITY_H
extern const char* CITY_NAMES[];
typedef enum {
    CITY_INVALID = -1,
    CITY_TEL_AVIV,
    CITY_JERUSALEM,
    CITY_HAIFA,
    CITY_BEER_SHEVA,
    CITY_NETANYA,
    CITY__COUNT
} CityId;

#endif
