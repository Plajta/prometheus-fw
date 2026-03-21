#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef void (*alarm_callback_t)(void *user_data);

struct alarm_entry {
    uint32_t timestamp;
    alarm_callback_t cb;
    void *user_data;
    bool active;
};

/**
 * @brief Schedule an alarm at a specific Unix timestamp (seconds).
 *
 * @param timestamp Unix timestamp in seconds.
 * @param cb Callback function to trigger.
 * @param user_data User data to pass to the callback.
 * @return 0 on success, or a negative error code.
 */
int alarm_set(uint32_t timestamp, alarm_callback_t cb, void *user_data);

/**
 * @brief Cancel all alarms matching the given callback.
 * 
 * @param cb Callback to match.
 */
void alarm_cancel(alarm_callback_t cb);

/**
 * @brief Initialize the alarm system.
 */
void alarm_init(void);

/**
 * @brief Notify the alarm system that the real-time clock has been updated.
 */
void alarm_time_sync_event(void);
