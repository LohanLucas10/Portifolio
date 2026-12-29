#ifndef STRATEGY_H
#define STRATEGY_H

#include "driver.h"

typedef struct {
    char last_recommendation[128];
    int focus_driver;
} StrategyState;

void strategy_init(StrategyState *state);
float score_pit_decision(const Driver *d, float gap_ahead);
void run_strategy(Driver drivers[MAX_DRIVERS], StrategyState *state, int lap, int tick);

#endif
