#pragma once

#include <stdbool.h>
#include <stdint.h>

struct alarm_daytime {
    uint8_t hours;
    uint8_t minutes;
};

struct pill_alarm_daytimes {
    struct alarm_daytime morning;
    struct alarm_daytime evening;
};

enum batch_of_day {
    MORNING_BATCH,
    EVENING_BATCH
};

struct pill_alarm_config {
    enum batch_of_day n_batch_of_day;
};

extern struct pill_alarm_daytimes main_pill_alarms;
extern uint32_t alarm_repetition_period;
extern uint16_t pill_state;
extern bool do_not_disturb;

/**
 * @brief Checks if the lid corresponding to the currently ringing alarm is open.
 */
bool is_correct_lid_open(void);

void snooze_pill_alarm(void);
void cancel_pill_alarm(void);

void pill_alarm_button_pressed(void);
void pill_alarm_pouring_detected(void);
void pill_alarm_lid_changed(void);

void set_pill_state_bit(uint8_t day, uint8_t phase, bool taken);
void schedule_pill_alarm(void);
