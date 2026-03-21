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
extern uint32_t alarm_repetition_period;
extern uint16_t pill_state;
extern bool do_not_disturb;

void set_pill_state_bit(uint8_t day, uint8_t phase, bool taken);
void schedule_pill_alarm();
