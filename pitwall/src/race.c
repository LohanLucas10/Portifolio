#include "race.h"

#include <stdlib.h>
#include <string.h>

#include "logger.h"
#include "telemetry.h"

/* Cada passo vale 18 s de pista, uns 4 passos por volta. O consumo, o desgaste
   e a chance dos eventos sao por passo e foram calibrados para esse tamanho. */
static const float TICK_SECONDS = 18.0f;
static const float TRACK_KM = 5.30f;

static float driver_progress(const RaceState *race, int idx) {
    return race->distance_km[idx] / TRACK_KM;
}

static void recalc_positions_and_gaps(RaceState *race) {
    int order[MAX_DRIVERS];
    float leader_dist_km;
    float leader_speed;

    for (int i = 0; i < MAX_DRIVERS; ++i) {
        order[i] = i;
    }

    for (int i = 0; i < MAX_DRIVERS - 1; ++i) {
        int best = i;
        for (int j = i + 1; j < MAX_DRIVERS; ++j) {
            if (driver_progress(race, order[j]) > driver_progress(race, order[best])) {
                best = j;
            }
        }
        if (best != i) {
            int tmp = order[i];
            order[i] = order[best];
            order[best] = tmp;
        }
    }

    leader_dist_km = race->distance_km[order[0]];
    leader_speed = race->drivers[order[0]].speed_kph > 40.0f ? race->drivers[order[0]].speed_kph : 40.0f;

    for (int pos = 0; pos < MAX_DRIVERS; ++pos) {
        int idx = order[pos];
        float gap_km = leader_dist_km - race->distance_km[idx];
        float gap_seconds = (gap_km / leader_speed) * 3600.0f;
        race->drivers[idx].position = pos + 1;
        race->drivers[idx].gap_to_leader = pos == 0 ? 0.0f : (gap_seconds > 0.0f ? gap_seconds : 0.0f);
    }
}

static void advance_laps(RaceState *race) {
    for (int i = 0; i < MAX_DRIVERS; ++i) {
        Driver *d = &race->drivers[i];
        float tick_hours = TICK_SECONDS / 3600.0f;
        float max_dist = (float)race->total_laps * TRACK_KM;
        int completed;

        if (race->distance_km[i] >= max_dist) {
            continue;
        }

        race->distance_km[i] += d->speed_kph * tick_hours;
        if (race->distance_km[i] > max_dist) {
            race->distance_km[i] = max_dist;
        }

        /* Na chegada a divisao em float pode dar 29.99999 e a corrida nunca
           acabaria, por isso quem fez a distancia toda conta como completo. */
        completed = race->distance_km[i] >= max_dist
                        ? race->total_laps
                        : (int)(race->distance_km[i] / TRACK_KM);
        race->completed_laps[i] = completed;
        d->lap = completed >= race->total_laps ? race->total_laps : completed + 1;
    }
}

void race_init(RaceState *race, int total_laps) {
    memset(race, 0, sizeof(*race));

    init_drivers(race->drivers);
    events_init(&race->events);
    strategy_init(&race->strategy);
    alerts_init(&race->alerts, race->drivers);

    race->total_laps = total_laps > 0 ? total_laps : 30;
    race->tick = 0;
    race->leader_lap = 1;
    race->finished = false;
}

void race_step(RaceState *race) {
    int leader_idx = 0;

    if (race->finished) {
        return;
    }

    race->tick += 1;
    update_drivers(race->drivers, race->tick);
    advance_laps(race);
    recalc_positions_and_gaps(race);

    for (int i = 0; i < MAX_DRIVERS; ++i) {
        if (race->drivers[i].position == 1) {
            leader_idx = i;
            break;
        }
    }

    race->leader_lap = race->drivers[leader_idx].lap;
    run_strategy(race->drivers, &race->strategy, race->leader_lap, race->tick);
    trigger_events(race->drivers, &race->events, race->leader_lap, race->tick);
    run_alerts(race->drivers, &race->alerts, race->leader_lap, race->tick);

    if (race->completed_laps[leader_idx] >= race->total_laps) {
        race->finished = true;
        log_lap(race->total_laps, "BANDEIRA QUADRICULADA: Vencedor %s", race->drivers[leader_idx].name);
    }
}

bool race_is_finished(const RaceState *race) {
    return race->finished;
}

int race_frame_delay_ms(const RaceState *race) {
    float progress = (float)race->leader_lap / (float)(race->total_laps > 0 ? race->total_laps : 30);
    int leader_idx = 0;
    int sector = 1;
    int base_ms;
    int jitter;
    int delay_ms;

    for (int i = 0; i < MAX_DRIVERS; ++i) {
        if (race->drivers[i].position == 1) {
            leader_idx = i;
            break;
        }
    }
    sector = race->drivers[leader_idx].sector;

    if (progress <= 0.20f) {
        base_ms = (sector == 1) ? 720 : (sector == 2 ? 980 : 840);
    } else if (progress <= 0.75f) {
        base_ms = (sector == 1) ? 900 : (sector == 2 ? 1200 : 1040);
    } else {
        base_ms = (sector == 1) ? 760 : (sector == 2 ? 980 : 860);
    }

    if (strstr(race->events.latest_event, "ULTRAPASSAGEM") ||
        strstr(race->events.latest_event, "INCIDENTE") ||
        strstr(race->events.latest_event, "PIT STOP")) {
        base_ms += 230;
    }
    if (race->alerts.has_new_alert) {
        base_ms += 160;
    }
    for (int i = 0; i < MAX_DRIVERS; ++i) {
        if (race->drivers[i].in_pit) {
            base_ms += 120;
            break;
        }
    }

    jitter = (rand() % 231) - 90;
    delay_ms = base_ms + jitter;
    if (delay_ms < 550) {
        delay_ms = 550;
    }
    if (delay_ms > 1700) {
        delay_ms = 1700;
    }
    return delay_ms;
}
