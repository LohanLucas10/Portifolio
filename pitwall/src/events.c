#include "events.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "logger.h"

static float randf(float min, float max) {
    float t = (float)rand() / (float)RAND_MAX;
    return min + t * (max - min);
}

static int randi(int min, int max) {
    if (max <= min) {
        return min;
    }
    return min + (rand() % (max - min + 1));
}

static void set_event(EventState *state, const char *msg) {
    snprintf(state->latest_event, sizeof(state->latest_event), "%s", msg);
}

static void do_pit_stop(Driver *d, EventState *state, int lap) {
    const char *next = "MEDIO";

    if (strcmp(d->tire_compound, "MACIO") == 0) {
        next = "DURO";
    } else if (strcmp(d->tire_compound, "MEDIO") == 0) {
        next = "DURO";
    } else if (d->fuel_level < 30.0f) {
        next = "MACIO";
    }

    d->in_pit = true;
    d->pit_stops += 1;
    d->speed_kph = 82.0f + randf(-4.0f, 5.0f);
    d->tire_wear = 0.05f + randf(0.0f, 0.04f);
    d->engine_temp -= randf(1.8f, 3.4f);
    if (d->engine_temp < 90.0f) {
        d->engine_temp = 90.0f;
    }
    snprintf(d->tire_compound, sizeof(d->tire_compound), "%s", next);

    snprintf(d->alert_msg, sizeof(d->alert_msg), "PIT STOP (%s)", d->tire_compound);
    d->has_alert = true;

    set_event(state, d->alert_msg);
    log_lap(lap, "%s -- PIT STOP. Novo composto: %s. Combustivel: %.0f%%",
            d->name, d->tire_compound, d->fuel_level);
}

static void maybe_release_from_pit(Driver *d, EventState *state, int idx) {
    if (!d->in_pit) {
        return;
    }
    if (state->pit_ticks_left[idx] > 0) {
        state->pit_ticks_left[idx] -= 1;
        return;
    }
    d->in_pit = false;
    d->speed_kph = 275.0f + randf(-8.0f, 12.0f);
    d->has_alert = false;
    d->alert_msg[0] = '\0';
}

static void maybe_fastest_sector(Driver *d, EventState *state, int lap) {
    float chance = 0.03f + (d->speed_kph > 320.0f ? 0.02f : 0.0f);
    if (randf(0.0f, 1.0f) > chance) {
        return;
    }

    state->has_fastest_sector = true;
    state->fastest_sector = d->sector;
    state->fastest_sector_time = 27.8f + randf(-0.7f, 0.8f);
    snprintf(state->fastest_driver, sizeof(state->fastest_driver), "%s", d->name);
    snprintf(state->latest_event, sizeof(state->latest_event), "%s -- Setor mais rapido %d (%.2fs)",
             d->name, d->sector, state->fastest_sector_time);

    log_lap(lap, "%s -- Setor mais rapido %d: %.2fs",
            d->name, d->sector, state->fastest_sector_time);
}

static void maybe_mechanical_warning(Driver *d, EventState *state, int lap) {
    if (d->engine_temp < 115.0f) {
        return;
    }
    if (randf(0.0f, 1.0f) > 0.40f) {
        return;
    }

    d->speed_kph = d->speed_kph > 302.0f ? 302.0f : d->speed_kph;
    d->has_alert = true;
    snprintf(d->alert_msg, sizeof(d->alert_msg), "ALERTA MECANICO %.0fC", d->engine_temp);
    set_event(state, d->alert_msg);
    log_lap(lap, "ALERTA: %s -- Temp. do motor %.0fC. Velocidade limitada.", d->name, d->engine_temp);
}

static void maybe_rhythm_loss(Driver *d, EventState *state, int lap) {
    if (d->fuel_level > 18.0f || d->tire_wear < 0.68f) {
        return;
    }
    if (randf(0.0f, 1.0f) > 0.35f) {
        return;
    }

    d->lap_time += randf(0.8f, 1.9f);
    d->speed_kph -= randf(6.0f, 13.0f);
    if (d->speed_kph < 250.0f) {
        d->speed_kph = 250.0f;
    }
    snprintf(d->alert_msg, sizeof(d->alert_msg), "PERDA DE RITMO");
    d->has_alert = true;
    set_event(state, d->alert_msg);
    log_lap(lap, "%s -- Perda de ritmo (combustivel %.1f%%, pneu %.2f)", d->name, d->fuel_level, d->tire_wear);
}

static void maybe_incident(Driver *d, EventState *state, int lap) {
    float risk = 0.006f + d->tire_wear * 0.01f;
    if (randf(0.0f, 1.0f) > risk) {
        return;
    }

    d->speed_kph -= randf(20.0f, 45.0f);
    if (d->speed_kph < 240.0f) {
        d->speed_kph = 240.0f;
    }
    d->lap_time += randf(1.4f, 2.5f);
    d->has_alert = true;
    snprintf(d->alert_msg, sizeof(d->alert_msg), "INCIDENTE LEVE");
    set_event(state, d->alert_msg);
    log_lap(lap, "INCIDENTE: %s -- incidente leve, ritmo comprometido", d->name);
}

static void maybe_overtake(Driver drivers[MAX_DRIVERS], EventState *state, int lap) {
    int idx = randi(1, MAX_DRIVERS - 1);
    Driver *chaser = &drivers[idx];
    Driver *ahead = &drivers[idx - 1];
    float gap = chaser->gap_to_leader - ahead->gap_to_leader;
    float delta = chaser->speed_kph - ahead->speed_kph;

    if (chaser->in_pit || ahead->in_pit) {
        return;
    }
    if (gap > 0.8f || delta < 4.0f) {
        return;
    }
    if (randf(0.0f, 1.0f) > 0.40f) {
        return;
    }

    {
        int pos_a = ahead->position;
        int pos_c = chaser->position;
        ahead->position = pos_c;
        chaser->position = pos_a;
    }

    snprintf(state->latest_event, sizeof(state->latest_event),
             "ULTRAPASSAGEM: %s passa %s por P%d", chaser->name, ahead->name, chaser->position);
    log_lap(lap, "ULTRAPASSAGEM: %s passa %s por P%d", chaser->name, ahead->name, chaser->position);
}

void events_init(EventState *state) {
    memset(state, 0, sizeof(*state));
    snprintf(state->latest_event, sizeof(state->latest_event), "Largada da corrida");
}

void trigger_events(Driver drivers[MAX_DRIVERS], EventState *state, int lap, int tick) {
    int i;
    int focus;
    (void)tick;

    state->has_fastest_sector = false;

    for (i = 0; i < MAX_DRIVERS; ++i) {
        maybe_release_from_pit(&drivers[i], state, i);
    }

    focus = randi(0, MAX_DRIVERS - 1);
    for (i = 0; i < MAX_DRIVERS; ++i) {
        Driver *d = &drivers[(focus + i) % MAX_DRIVERS];

        if (!d->in_pit) {
            if (d->tire_wear > 0.78f && randf(0.0f, 1.0f) < 0.36f) {
                do_pit_stop(d, state, lap);
                state->pit_ticks_left[(focus + i) % MAX_DRIVERS] = 2;
                break;
            }
            maybe_fastest_sector(d, state, lap);
            maybe_mechanical_warning(d, state, lap);
            maybe_rhythm_loss(d, state, lap);
            maybe_incident(d, state, lap);
        }
    }

    maybe_overtake(drivers, state, lap);
}
