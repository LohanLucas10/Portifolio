/* Testes das regras da corrida, sem biblioteca externa. Rode com: make test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "race.h"
#include "strategy.h"

static int falhas = 0;

#define CONFERE(cond, msg)                                        \
    do {                                                          \
        if (!(cond)) {                                            \
            printf("FALHOU %s:%d %s\n", __FILE__, __LINE__, msg); \
            ++falhas;                                             \
        }                                                         \
    } while (0)

#define LIMITE_PASSOS 2000

static int corre(RaceState *race, unsigned semente, int voltas) {
    int passos = 0;
    srand(semente);
    race_init(race, voltas);
    while (!race_is_finished(race) && passos < LIMITE_PASSOS) {
        race_step(race);
        ++passos;
    }
    return passos;
}

/* Ja aconteceu de o lider parar em 29.99999 voltas e a corrida nunca acabar. */
static void corrida_sempre_termina(void) {
    for (int voltas = 1; voltas <= 99; ++voltas) {
        RaceState race;
        int passos = corre(&race, (unsigned)voltas, voltas);
        CONFERE(passos < LIMITE_PASSOS, "a corrida nao terminou");
    }
}

static void posicoes_sem_repetir(void) {
    RaceState race;
    srand(3);
    race_init(&race, 30);
    for (int passo = 0; passo < LIMITE_PASSOS && !race_is_finished(&race); ++passo) {
        int visto[MAX_DRIVERS + 1] = {0};
        race_step(&race);
        for (int i = 0; i < MAX_DRIVERS; ++i) {
            int p = race.drivers[i].position;
            CONFERE(p >= 1 && p <= MAX_DRIVERS, "posicao fora da tabela");
            if (p >= 1 && p <= MAX_DRIVERS) {
                CONFERE(!visto[p], "dois pilotos na mesma posicao");
                visto[p] = 1;
            }
        }
    }
}

/* Com o passo pequeno demais o combustivel acabava na terceira volta. */
static void combustivel_chega_ao_fim(void) {
    for (unsigned s = 1; s <= 50; ++s) {
        RaceState race;
        corre(&race, s, 30);
        for (int i = 0; i < MAX_DRIVERS; ++i) {
            CONFERE(race.drivers[i].fuel_level > 0.0f, "piloto terminou sem combustivel");
            CONFERE(race.drivers[i].pit_stops <= 3, "paradas demais para 30 voltas");
        }
    }
}

static void mesma_semente_mesma_corrida(void) {
    RaceState a, b;
    corre(&a, 42, 30);
    corre(&b, 42, 30);
    for (int i = 0; i < MAX_DRIVERS; ++i) {
        CONFERE(a.drivers[i].position == b.drivers[i].position, "a mesma semente mudou o resultado");
    }
}

static void pneu_gasto_pede_box(void) {
    Driver d;
    float novo, gasto;
    memset(&d, 0, sizeof(d));
    d.position = 4;
    d.fuel_level = 50.0f;
    d.tire_wear = 0.05f;
    novo = score_pit_decision(&d, 1.0f);
    d.tire_wear = 0.95f;
    gasto = score_pit_decision(&d, 1.0f);
    CONFERE(gasto > novo, "pneu gasto deveria pesar mais na decisao");
    CONFERE(novo >= 0.0f && gasto <= 1.0f, "nota fora de 0 a 1");
}

int main(void) {
    corrida_sempre_termina();
    posicoes_sem_repetir();
    combustivel_chega_ao_fim();
    mesma_semente_mesma_corrida();
    pneu_gasto_pede_box();
    if (falhas == 0) {
        printf("tudo certo, 5 testes passaram\n");
    }
    return falhas ? 1 : 0;
}
