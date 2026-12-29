#include "dashboard.h"

#include <stdio.h>
#include <string.h>

static void wear_bar(float wear, char out[8]) {
    int filled;
    int i;
    wear = wear < 0.0f ? 0.0f : wear;
    wear = wear > 1.0f ? 1.0f : wear;
    filled = 4 - (int)(wear * 4.0f + 0.5f);
    if (filled < 0) {
        filled = 0;
    }
    if (filled > 4) {
        filled = 4;
    }
    for (i = 0; i < 4; ++i) {
        out[i] = i < filled ? '#' : '.';
    }
    out[4] = '\0';
}

static void order_by_position(const RaceState *race, int order[MAX_DRIVERS]) {
    int i;
    int j;

    for (i = 0; i < MAX_DRIVERS; ++i) {
        order[i] = i;
    }

    for (i = 0; i < MAX_DRIVERS - 1; ++i) {
        for (j = i + 1; j < MAX_DRIVERS; ++j) {
            if (race->drivers[order[j]].position < race->drivers[order[i]].position) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }
}

void dashboard_init(void) {
    printf("\033[2J\033[H");
    fflush(stdout);
}

void dashboard_render(const RaceState *race) {
    int order[MAX_DRIVERS];

    order_by_position(race, order);

    printf("\033[H");
    printf("+-----------------------------------------------------------------------+\n");
    printf("|%26sPITWALL - VOLTA %02d/%02d%24s|\n",
           "", race->leader_lap, race->total_laps, "");
    printf("+-----------------------------------------------------------------------+\n");
    printf("| P | PILOTO           | EQ  | VOL |     GAP | VEL | PNEU | COMB | TMP  |\n");
    printf("+-----------------------------------------------------------------------+\n");

    for (int i = 0; i < MAX_DRIVERS; ++i) {
        const Driver *d = &race->drivers[order[i]];
        char tire[8];
        char gap[12];
        wear_bar(d->tire_wear, tire);

        if (d->position == 1) {
            snprintf(gap, sizeof(gap), "LIDER");
        } else {
            /* a coluna tem 7 letras: de 100 s para cima sobra uma casa so */
            snprintf(gap, sizeof(gap), d->gap_to_leader < 99.995f ? "+%.2fs" : "+%.1fs", d->gap_to_leader);
        }

        printf("| %d | %-16.16s | %-3.3s | %3d | %7s | %3.0f | %-4s | %3.0f%% | %3.0fC |\n",
               d->position, d->name, d->team, d->lap, gap, d->speed_kph,
               tire, d->fuel_level, d->engine_temp);
    }

    printf("+-----------------------------------------------------------------------+\n");
    printf("| EVENTO:  %-60.60s |\n", race->events.latest_event);
    printf("| ESTRAT.: %-60.60s |\n", race->strategy.last_recommendation);
    printf("| ALERTA:  %-60.60s |\n", race->alerts.latest_alert);
    printf("+-----------------------------------------------------------------------+\n");
    fflush(stdout);
}

void dashboard_close(void) {
    printf("\n");
    fflush(stdout);
}
