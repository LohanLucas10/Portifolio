#include "strategy.h"

#include <stdio.h>
#include <string.h>

#include "logger.h"

static float clampf(float v, float lo, float hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static int find_index_by_position(Driver drivers[MAX_DRIVERS], int position) {
    for (int i = 0; i < MAX_DRIVERS; ++i) {
        if (drivers[i].position == position) {
            return i;
        }
    }
    return -1;
}

static float calc_gap_ahead(Driver drivers[MAX_DRIVERS], int idx) {
    int ahead_idx;
    int pos = drivers[idx].position;
    if (pos <= 1) {
        return 99.0f;
    }
    ahead_idx = find_index_by_position(drivers, pos - 1);
    if (ahead_idx < 0) {
        return 99.0f;
    }
    return drivers[idx].gap_to_leader - drivers[ahead_idx].gap_to_leader;
}

static float calc_position_risk(const Driver *d) {
    if (d->position <= 2) {
        return 0.35f;
    }
    if (d->position <= 5) {
        return 0.55f;
    }
    return 0.72f;
}

float score_pit_decision(const Driver *d, float gap_ahead) {
    float fuel_factor = 1.0f - clampf(d->fuel_level / 100.0f, 0.0f, 1.0f);
    float position_risk = calc_position_risk(d);
    float gap_factor = 1.0f - clampf(gap_ahead / 3.5f, 0.0f, 1.0f);
    float score = (d->tire_wear * 0.45f) + (fuel_factor * 0.20f) +
                  (position_risk * 0.20f) + (gap_factor * 0.15f);
    return clampf(score, 0.0f, 1.0f);
}

void strategy_init(StrategyState *state) {
    memset(state, 0, sizeof(*state));
    state->focus_driver = 0;
    snprintf(state->last_recommendation, sizeof(state->last_recommendation), "Sem atualizacao de estrategia");
}

void run_strategy(Driver drivers[MAX_DRIVERS], StrategyState *state, int lap, int tick) {
    int idx;
    Driver *d;
    float gap_ahead;
    float score;

    if (tick % 3 != 0) {
        return;
    }

    idx = state->focus_driver % MAX_DRIVERS;
    state->focus_driver = (state->focus_driver + 1) % MAX_DRIVERS;
    d = &drivers[idx];

    if (d->in_pit) {
        return;
    }

    gap_ahead = calc_gap_ahead(drivers, idx);
    score = score_pit_decision(d, gap_ahead);

    if (score > 0.72f) {
        snprintf(state->last_recommendation, sizeof(state->last_recommendation),
                 "%s -- Janela de undercut aberta, box agora para ganhar P%d",
                 d->name, d->position > 1 ? d->position - 1 : 1);
        log_lap(lap, "ESTRATEGIA: %s -- Janela de undercut aberta. Box recomendado.", d->name);
        return;
    }

    if (d->tire_wear < 0.62f && d->fuel_level > 25.0f) {
        snprintf(state->last_recommendation, sizeof(state->last_recommendation),
                 "%s -- Pneu ainda viavel, ataque por mais 3 voltas", d->name);
        log_lap(lap, "ESTRATEGIA: %s -- Pneu ainda viavel. Fase de ataque.", d->name);
        return;
    }

    if (d->fuel_level < 14.0f && gap_ahead > 2.3f) {
        snprintf(state->last_recommendation, sizeof(state->last_recommendation),
                 "%s -- Modo de economia de combustivel recomendado, gap alto para perseguir", d->name);
        log_lap(lap, "ESTRATEGIA: %s -- Modo de economia de combustivel recomendado.", d->name);
        return;
    }

    if (gap_ahead > 0.8f && gap_ahead < 1.8f && d->tire_wear < 0.70f) {
        snprintf(state->last_recommendation, sizeof(state->last_recommendation),
                 "%s -- Oportunidade de overcut detectada contra o carro da frente", d->name);
        log_lap(lap, "ESTRATEGIA: %s -- Oportunidade de overcut detectada.", d->name);
        return;
    }

    snprintf(state->last_recommendation, sizeof(state->last_recommendation),
             "%s -- Manter ritmo atual, estrategia neutra", d->name);
}
