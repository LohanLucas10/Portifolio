#include "telemetry.h"

#include <stdlib.h>
#include <string.h>

static float randf(float min, float max) {
    float t = (float)rand() / (float)RAND_MAX;
    return min + t * (max - min);
}

static float clampf(float v, float lo, float hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static float compound_wear_rate(const char *compound) {
    if (strcmp(compound, "MACIO") == 0) {
        return 0.010f;
    }
    if (strcmp(compound, "MEDIO") == 0) {
        return 0.007f;
    }
    return 0.005f;
}

static float sector_base_speed(int sector) {
    if (sector == 1) {
        return 316.0f;
    }
    if (sector == 2) {
        return 252.0f;
    }
    return 288.0f;
}

void update_drivers(Driver drivers[MAX_DRIVERS], int tick) {
    (void)tick;

    for (int i = 0; i < MAX_DRIVERS; ++i) {
        Driver *d = &drivers[i];
        float wear_penalty = d->tire_wear * 22.0f;
        float heat_penalty = 0.0f;
        float low_fuel_boost = 0.0f;
        float base_speed = sector_base_speed(d->sector);
        float style = 1.0f + randf(-0.08f, 0.08f);
        float lap_delta;

        if (d->in_pit) {
            d->speed_kph = clampf(80.0f + randf(-8.0f, 8.0f), 60.0f, 95.0f);
            d->engine_temp = clampf(d->engine_temp - randf(0.7f, 1.7f), 86.0f, 125.0f);
            d->sector_time = clampf(d->sector_time + 0.7f, 25.0f, 38.0f);
            continue;
        }

        if (d->engine_temp > 112.0f) {
            heat_penalty = (d->engine_temp - 112.0f) * 1.3f;
        }

        if (d->fuel_level < 30.0f) {
            low_fuel_boost = (30.0f - d->fuel_level) * 0.12f;
        }

        d->speed_kph = base_speed * style - wear_penalty - heat_penalty + low_fuel_boost + randf(-5.0f, 5.0f);
        d->speed_kph = clampf(d->speed_kph, 185.0f, 338.0f);

        d->fuel_level -= randf(0.45f, 0.75f);
        d->fuel_level = clampf(d->fuel_level, 0.0f, 100.0f);

        d->tire_wear += compound_wear_rate(d->tire_compound) * randf(0.9f, 1.25f);
        d->tire_wear = clampf(d->tire_wear, 0.0f, 1.0f);

        d->engine_temp += randf(-0.5f, 1.3f) + (d->speed_kph > 325.0f ? 0.5f : 0.0f);
        d->engine_temp = clampf(d->engine_temp, 86.0f, 124.0f);

        lap_delta = randf(-0.20f, 0.34f) + d->tire_wear * 1.6f + (d->engine_temp > 110.0f ? 0.24f : 0.0f);
        d->lap_time = clampf(d->lap_time + lap_delta, 84.8f, 98.0f);
        if (d->lap_time < d->best_lap) {
            d->best_lap = d->lap_time;
        }

        d->sector_time += randf(0.18f, 0.55f);
        if (d->sector_time > 32.5f) {
            d->sector = (d->sector % 3) + 1;
            d->sector_time = 26.8f + randf(-0.8f, 1.4f);
        }
    }
}
