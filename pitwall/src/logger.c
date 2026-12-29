#include "logger.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define CRIA_PASTA(p) _mkdir(p)
#else
#include <sys/stat.h>
#define CRIA_PASTA(p) mkdir(p, 0755)
#endif

static FILE *g_log_file = NULL;

/* A pasta logs nao vai para o git, entao num clone novo ela ainda nao existe. */
static void garante_pasta(const char *path) {
    char pasta[256];
    const char *barra = strrchr(path, '/');
    size_t n;

    if (!barra) {
        return;
    }
    n = (size_t)(barra - path);
    if (n == 0 || n >= sizeof(pasta)) {
        return;
    }
    memcpy(pasta, path, n);
    pasta[n] = '\0';
    CRIA_PASTA(pasta); /* se ja existe, o fopen abaixo decide */
}

int logger_init(const char *path) {
    garante_pasta(path);
    g_log_file = fopen(path, "w");
    if (!g_log_file) {
        return -1;
    }

    setvbuf(g_log_file, NULL, _IOLBF, 0);
    log_line("=== Log de corrida PitWall iniciado ===");
    return 0;
}

void logger_close(void) {
    if (!g_log_file) {
        return;
    }
    log_line("=== Log de corrida PitWall finalizado ===");
    fclose(g_log_file);
    g_log_file = NULL;
}

void log_line(const char *fmt, ...) {
    va_list args;

    if (!g_log_file) {
        return;
    }

    va_start(args, fmt);
    vfprintf(g_log_file, fmt, args);
    va_end(args);

    fputc('\n', g_log_file);
    fflush(g_log_file);
}

void log_lap(int lap, const char *fmt, ...) {
    va_list args;

    if (!g_log_file) {
        return;
    }

    fprintf(g_log_file, "[VOLTA %02d] ", lap);

    va_start(args, fmt);
    vfprintf(g_log_file, fmt, args);
    va_end(args);

    fputc('\n', g_log_file);
    fflush(g_log_file);
}
