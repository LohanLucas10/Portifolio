#ifndef ALERTS_H
#define ALERTS_H

#include <stdbool.h>

#include "driver.h"

typedef struct {
    int thermal_ticks[MAX_DRIVERS];
    int pace_loss_laps[MAX_DRIVERS];
    float prev_lap_time[MAX_DRIVERS];
    int last_lap_seen[MAX_DRIVERS];
    float rolling_speed_sum[MAX_DRIVERS];
    int rolling_speed_count[MAX_DRIVERS];
    char latest_alert[128];
    bool has_new_alert;
} AlertState;

void alerts_init(AlertState *state, Driver drivers[MAX_DRIVERS]);
void run_alerts(Driver drivers[MAX_DRIVERS], AlertState *state, int lap, int tick);

#endif
