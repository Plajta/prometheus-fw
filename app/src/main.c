/*
 * Copyright (c) 2026 Plajta corp.
 * Copyright (c) 2016 Intel Corporation
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/dfu/mcuboot.h>
#include "ble.h"
#include "protocol.h"
#include "shell.h"

#include <app_version.h>

LOG_MODULE_REGISTER(main, CONFIG_APP_LOG_LEVEL);

#define SLEEP_TIME_MS   1000

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
const struct device *uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart0));

int main(void)
{
	int ret;
	bool led_state = true;

	printk("PlajTime FW version: %s\n", APP_VERSION_STRING);

	if (!gpio_is_ready_dt(&led)) return 0;

	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
	if (ret < 0) return 0;

	if (!device_is_ready(uart_dev)) return 0;

	if (ble_time_init() != 0) return 0;

	if (!boot_is_img_confirmed()) {
		int err = boot_write_img_confirmed();
		if (err) {
			printk("Failed to confirm image: %d\n", err);
		} else {
			printk("Image confirmed!\n");
		}
	}

	while (1) {
		ret = gpio_pin_toggle_dt(&led);
		if (ret < 0) {
			return 0;
		}

		led_state = !led_state;

        struct bt_cts_time_format now;
        if (ble_time_get_current(&now) == 0) {
            printk("Display Clock: %04u-%02u-%02u %02u:%02u:%02u\n",
                    now.year, now.mon, now.mday,
                    now.hours, now.min, now.sec);
        }

        ble_time_notify();

		k_msleep(SLEEP_TIME_MS);
	}
	return 0;
}
