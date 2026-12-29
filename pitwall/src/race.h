#ifndef RACE_H
#define RACE_H

#include <stdbool.h>

#include "alerts.h"
#include "driver.h"
#include "events.h"
#include "strategy.h"

typedef struct {
    Driver drivers[MAX_DRIVERS];
    EventState events;
    StrategyState strategy;
    AlertState alerts;
    float distance_km[MAX_DRIVERS];
    int completed_laps[MAX_DRIVERS];
    int total_laps;
    int tick;
    int leader_lap;
    bool finished;
} RaceState;

void race_init(RaceState *race, int total_laps);
void race_step(RaceState *race);
bool race_is_finished(const RaceState *race);
int race_frame_delay_ms(const RaceState *race);

#endif
