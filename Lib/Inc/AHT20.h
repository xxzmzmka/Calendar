//
// Created by xxzmz on 6/5/2026.
//

#ifndef CALENDAR_AHT20_H
#define CALENDAR_AHT20_H

#include "stdio.h"
#include "string.h"
#include "i2c.h"

void aht20_init();
void aht20_read(float* temperature, float* humidity);
#endif //CALENDAR_AHT20_H
