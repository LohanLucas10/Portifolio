#ifndef DRIVER_H
#define DRIVER_H

#include <stdbool.h>

#define MAX_DRIVERS 8

typedef struct {
    char name[32];
    char team[32];
    int position;
    int lap;
    float speed_kph;
    float lap_time;
    float best_lap;
    float gap_to_leader;
    float tire_wear;
    float fuel_level;
    float engine_temp;
    int pit_stops;
    bool in_pit;
    bool has_alert;
    char alert_msg[64];
    char tire_compound[8];
    int sector;
    float sector_time;
} Driver;

void init_drivers(Driver drivers[MAX_DRIVERS]);
void clear_driver_alert(Driver *d);

#endif
