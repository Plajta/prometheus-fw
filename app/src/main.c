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

#include "zephyr/device.h"
#include "zephyr/drivers/sensor.h"

#include "include/ble.h"
#include "include/lid.h"
#include "include/but.h"
#include "include/mpu.h"
#include "include/alarm.h"
#include "include/pill_alarm.h"
#include "include/indicator.h"

#include <app_version.h>

LOG_MODULE_REGISTER(main, CONFIG_APP_LOG_LEVEL);

#define SLEEP_TIME_MS 1000

// Devices
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
const struct device *const mpu6050 = DEVICE_DT_GET_ONE(invensense_mpu6050);

int main(void)
{
	int ret;
	bool led_state = true;

	printk("Prometheus FW version: %s\n", APP_VERSION_STRING);

	if (!gpio_is_ready_dt(&led)) return 0;

	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
	if (ret < 0) return 0;

	if (ble_time_init() != 0) return 0;

	alarm_init();
	schedule_pill_alarm();

	if (!boot_is_img_confirmed()) {
		int err = boot_write_img_confirmed();
		if (err) {
			printk("Failed to confirm image: %d\n", err);
		} else {
			printk("Image confirmed!\n");
		}
	}

	// Neopixel LEDs setup
	// if (neopixel_configure() != 0) {
	// 	printk("Error setting up Neopixel board\n");
	// 	return 0;
	// }

	// MPU6050 trigger setup
	if (!device_is_ready(mpu6050)) {
		printk("MPU6050 not ready\n");
		return 0;
	}
	static struct sensor_trigger mpu_trigger;
	if (set_mpu_trigger(&mpu_trigger, mpu6050) != 0) {
		printk("Cannot configure MPU trigger\n");
		return 0;
	}

	// HALL-sensor trigger setup
	if (hall_configure() != 0) {
		return 0;
	}

	// Button trigger setup
	if (button_configure() != 0) {
		return 0;
	}

	while (1) {
		ret = gpio_pin_toggle_dt(&led);
		if (ret < 0) {
			return 0;
		}

		led_state = !led_state;

        ble_time_notify();
        ble_temp_notify();

		k_msleep(SLEEP_TIME_MS);
	}
	return 0;
}
