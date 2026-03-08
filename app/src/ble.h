#pragma once

#include <zephyr/sys/util.h>
#include <zephyr/bluetooth/services/cts.h>

/**
 * @brief Initializes the Bluetooth stack, CTS service, and starts advertising.
 * @return 0 on success, or a negative error code.
 */
int ble_time_init(void);

/**
 * @brief Checks if the time has been synchronized from a connected phone.
 * @return true if synced, false otherwise.
 */
bool ble_time_is_synced(void);

/**
 * @brief Gets the current synchronized time.
 * @param cts_time Pointer to the struct to fill with current time.
 * @return 0 on success, or a negative error code if not synced.
 */
int ble_time_get_current(struct bt_cts_time_format *cts_time);
