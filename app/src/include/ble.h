#pragma once

#include <zephyr/sys/util.h>
#include <zephyr/bluetooth/services/cts.h>

/**
 * @brief Initializes the Bluetooth stack, CTS service, and starts advertising.
 * @return 0 on success, or a negative error code.
 */
int ble_time_init(void);

/**
 * @brief Gets the current synchronized time.
 * @param cts_time Pointer to the struct to fill with current time.
 * @return 0 on success, or a negative error code if not synced.
 */
int ble_time_get_current(struct bt_cts_time_format *cts_time);

/**
 * @brief Gets the current synchronized time in Unix milliseconds.
 * @return Current Unix time in milliseconds.
 */
int64_t ble_time_get_unix_ms(void);

/**
 * @brief Sends a temperature notification to the connected client.
 */
void ble_temp_notify(void);

/**
 * @brief Sends a pill state notification to the connected client.
 */
void ble_pill_state_notify(void);

/**
 * @brief Sends a time notification to the connected client if they are subscribed.
 */
void ble_time_notify(void);
