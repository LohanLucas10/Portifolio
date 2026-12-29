#include "driver.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *name;
    const char *team;
    float speed;
    float lap_time;
    float best_lap;
    float tire_wear;
    float fuel;
    float temp;
    const char *compound;
} DriverSeed;

void init_drivers(Driver drivers[MAX_DRIVERS]) {
    static const DriverSeed seeds[MAX_DRIVERS] = {
        {"M. Verstappen", "RBR", 318.2f, 88.3f, 88.3f, 0.08f, 100.0f, 99.1f, "MACIO"},
        {"L. Hamilton", "MER", 314.7f, 88.9f, 88.9f, 0.09f, 100.0f, 98.3f, "MEDIO"},
        {"G. Bortoleto", "SAU", 312.9f, 89.2f, 89.2f, 0.10f, 100.0f, 100.2f, "MACIO"},
        {"Lohan Lucas", "MAPOGOS", 311.6f, 89.4f, 89.4f, 0.09f, 100.0f, 97.9f, "MEDIO"},
        {"Roberto Fernando", "MAPOGOS", 310.8f, 89.8f, 89.8f, 0.11f, 100.0f, 99.8f, "DURO"},
        {"Lucas Torres", "MAPOGOS", 309.7f, 90.1f, 90.1f, 0.12f, 100.0f, 98.9f, "DURO"},
        {"C. Leclerc", "FER", 308.2f, 90.4f, 90.4f, 0.10f, 100.0f, 99.4f, "MEDIO"},
        {"L. Norris", "MCL", 307.4f, 90.7f, 90.7f, 0.12f, 100.0f, 98.6f, "DURO"},
    };

    for (int i = 0; i < MAX_DRIVERS; ++i) {
        Driver *d = &drivers[i];
        memset(d, 0, sizeof(*d));

        snprintf(d->name, sizeof(d->name), "%s", seeds[i].name);
        snprintf(d->team, sizeof(d->team), "%s", seeds[i].team);
        snprintf(d->tire_compound, sizeof(d->tire_compound), "%s", seeds[i].compound);

        d->position = i + 1;
        d->lap = 1;
        d->speed_kph = seeds[i].speed;
        d->lap_time = seeds[i].lap_time;
        d->best_lap = seeds[i].best_lap;
        d->gap_to_leader = (float)i * 1.2f;
        d->tire_wear = seeds[i].tire_wear;
        d->fuel_level = seeds[i].fuel;
        d->engine_temp = seeds[i].temp;
        d->pit_stops = 0;
        d->in_pit = false;
        d->has_alert = false;
        d->alert_msg[0] = '\0';
        d->sector = 1;
        d->sector_time = 28.5f + (float)i * 0.15f;
    }
}

void clear_driver_alert(Driver *d) {
    if (!d) {
        return;
    }
    d->has_alert = false;
    d->alert_msg[0] = '\0';
}
