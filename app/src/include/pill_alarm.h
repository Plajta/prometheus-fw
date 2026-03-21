#pragma once

#include <stdint.h>

struct alarm_daytime {
    uint8_t hours;
    uint8_t minutes;
};

struct pill_alarm_daytimes {
    struct alarm_daytime morning;
    struct alarm_daytime evening;
};

extern struct pill_alarm_daytimes main_pill_alarms;

void schedule_pill_alarm();
