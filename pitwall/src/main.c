#ifndef _WIN32
#define _POSIX_C_SOURCE 199309L /* libera nanosleep com -std=c11 */
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "dashboard.h"
#include "logger.h"
#include "race.h"

static void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec espera = {ms / 1000, (ms % 1000) * 1000000L};
    nanosleep(&espera, NULL);
#endif
}

static void mostra_uso(const char *programa) {
    printf("Uso: %s [--voltas N] [--semente N] [--rapido]\n\n", programa);
    printf("  --voltas N    quantidade de voltas, de 1 a 99 (padrao: 30)\n");
    printf("  --semente N   repete a mesma corrida toda vez que usar o mesmo numero\n");
    printf("  --rapido      roda sem pausa entre as telas\n");
}

/* Le um inteiro inteiro mesmo: "10abc" e vazio nao passam. */
static int le_numero(const char *texto, long min, long max, long *saida) {
    char *fim = NULL;
    long valor;

    if (!texto || *texto == '\0') {
        return -1;
    }
    valor = strtol(texto, &fim, 10);
    if (*fim != '\0' || valor < min || valor > max) {
        return -1;
    }
    *saida = valor;
    return 0;
}

int main(int argc, char **argv) {
    RaceState race;
    long voltas = 30;
    long semente = (long)(time(NULL) & 0x7fffffff);
    int rapido = 0;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--voltas") == 0 && i + 1 < argc &&
            le_numero(argv[i + 1], 1, 99, &voltas) == 0) {
            ++i;
        } else if (strcmp(argv[i], "--semente") == 0 && i + 1 < argc &&
                   le_numero(argv[i + 1], 0, 0x7fffffff, &semente) == 0) {
            ++i;
        } else if (strcmp(argv[i], "--rapido") == 0) {
            rapido = 1;
        } else if (strcmp(argv[i], "--ajuda") == 0) {
            mostra_uso(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "opcao invalida: %s\n", argv[i]);
            mostra_uso(argv[0]);
            return 2;
        }
    }

    srand((unsigned int)semente);

    if (logger_init("logs/race_log.txt") != 0) {
        fprintf(stderr, "falha ao abrir logs/race_log.txt\n");
        return 1;
    }

    race_init(&race, (int)voltas);
    dashboard_init();
    log_line("PitWall iniciado com %d pilotos, %ld voltas, semente %ld", MAX_DRIVERS, voltas, semente);

    while (!race_is_finished(&race)) {
        int pausa_ms;

        race_step(&race);
        dashboard_render(&race);
        pausa_ms = race_frame_delay_ms(&race);
        if (!rapido) {
            sleep_ms(pausa_ms);
        }
    }

    dashboard_render(&race);
    dashboard_close();
    log_line("PitWall finalizado");
    logger_close();
    return 0;
}
