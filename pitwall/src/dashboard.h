#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "race.h"

void dashboard_init(void);
void dashboard_render(const RaceState *race);
void dashboard_close(void);

#endif
