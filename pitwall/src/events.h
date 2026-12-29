#ifndef EVENTS_H
#define EVENTS_H

#include <stdbool.h>

#include "driver.h"

typedef struct {
    char latest_event[128];
    bool has_fastest_sector;
    char fastest_driver[32];
    int fastest_sector;
    float fastest_sector_time;
    int pit_ticks_left[MAX_DRIVERS];
} EventState;

void events_init(EventState *state);
void trigger_events(Driver drivers[MAX_DRIVERS], EventState *state, int lap, int tick);

#endif
