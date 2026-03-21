#pragma once

#include <zephyr/drivers/gpio.h>
#include <stdint.h>

struct lid_config {
    struct gpio_dt_spec gpio;
    uint8_t day;   // 0-6 (Mon-Sun)
    uint8_t phase; // 0=morning, 1=evening
    const char *name;
};

/**
 * @brief Configure all hall sensors for lid detection.
 * @return 0 on success, or a negative error code.
 */
int hall_configure(void);
