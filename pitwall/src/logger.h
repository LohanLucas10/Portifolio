#ifndef LOGGER_H
#define LOGGER_H

#include <stdarg.h>

int logger_init(const char *path);
void logger_close(void);
void log_line(const char *fmt, ...);
void log_lap(int lap, const char *fmt, ...);

#endif
