#ifndef SYSTEM_HANDLER_H
#define SYSTEM_HANDLER_H

#include <Arduino.h> 

void setupWatchdog();

void feedWatchdog();

void initTime();

String getISOTimestamp();

void checkDailyReset();

#endif