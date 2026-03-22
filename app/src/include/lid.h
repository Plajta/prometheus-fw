#pragma once

#include <zephyr/drivers/gpio.h>
#include <stdint.h>

struct lid_config {
    struct gpio_dt_spec gpio;
    uint8_t day;   // 0-6 (Mon-Sun)
    uint8_t phase; // 0=morning, 1=evening
    const char *name;
};

struct lid_status {
    uint8_t open_mask;
    uint8_t count;
};

/**
 * @brief Get the current status of all lids.
 */
void get_lid_status(struct lid_status *status);

/**
 * @brief Checks if a specific day/phase lid is open.
 */
bool is_specific_lid_open(uint8_t day, uint8_t phase);

/**
 * @brief Configure all hall sensors for lid detection.
 * @return 0 on success, or a negative error code.
 */
int hall_configure(void);
