#include "alerts.h"

#include <stdio.h>
#include <string.h>

#include "logger.h"

static void publish_alert(Driver *d, AlertState *state, int lap, const char *msg) {
    snprintf(d->alert_msg, sizeof(d->alert_msg), "%s", msg);
    d->has_alert = true;
    snprintf(state->latest_alert, sizeof(state->latest_alert), "%s -- %s", d->name, msg);
    state->has_new_alert = true;
    log_lap(lap, "ALERTA: %s -- %s", d->name, msg);
}

void alerts_init(AlertState *state, Driver drivers[MAX_DRIVERS]) {
    memset(state, 0, sizeof(*state));
    snprintf(state->latest_alert, sizeof(state->latest_alert), "Sem alertas");

    for (int i = 0; i < MAX_DRIVERS; ++i) {
        state->prev_lap_time[i] = drivers[i].lap_time;
        state->last_lap_seen[i] = drivers[i].lap;
    }
}

void run_alerts(Driver drivers[MAX_DRIVERS], AlertState *state, int lap, int tick) {
    int i;
    (void)tick;
    state->has_new_alert = false;

    for (i = 0; i < MAX_DRIVERS; ++i) {
        Driver *d = &drivers[i];
        float avg_speed;
        float pace_growth;

        if (d->engine_temp > 112.0f) {
            state->thermal_ticks[i] += 1;
        } else {
            state->thermal_ticks[i] = 0;
        }
        if (state->thermal_ticks[i] >= 3) {
            publish_alert(d, state, lap, "[ALERTA TERMICO]");
            state->thermal_ticks[i] = 0;
        }

        if (d->lap != state->last_lap_seen[i]) {
            pace_growth = (d->lap_time - state->prev_lap_time[i]) /
                          (state->prev_lap_time[i] > 0.1f ? state->prev_lap_time[i] : 1.0f);
            if (pace_growth > 0.04f) {
                state->pace_loss_laps[i] += 1;
            } else {
                state->pace_loss_laps[i] = 0;
            }
            state->prev_lap_time[i] = d->lap_time;
            state->last_lap_seen[i] = d->lap;
        }
        if (state->pace_loss_laps[i] >= 2) {
            publish_alert(d, state, lap, "[PERDA DE RITMO DETECTADA]");
            state->pace_loss_laps[i] = 0;
        }

        if (d->tire_wear > 0.85f && !d->in_pit) {
            publish_alert(d, state, lap, "[DESGASTE CRITICO DE PNEU]");
        }

        if (d->fuel_level < 8.0f) {
            publish_alert(d, state, lap, "[ALERTA DE COMBUSTIVEL BAIXO]");
        }

        state->rolling_speed_sum[i] += d->speed_kph;
        state->rolling_speed_count[i] += 1;
        avg_speed = state->rolling_speed_sum[i] / (float)state->rolling_speed_count[i];
        if (state->rolling_speed_count[i] >= 6 && d->speed_kph < avg_speed - 30.0f) {
            publish_alert(d, state, lap, "[ANOMALIA DE DESEMPENHO]");
        }
    }
}
