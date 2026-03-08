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
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/shell/shell.h>
#include <zephyr/posix/time.h>
#include "ble.h"

#include <app_version.h>

LOG_MODULE_REGISTER(main, CONFIG_APP_LOG_LEVEL);

#define SLEEP_TIME_MS   1000

#define MAX_PAYLOAD_SIZE 255
#define PACKET_OVERHEAD  4  // Header(1) + ID(1) + Len(1) + Checksum(1)

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
const struct device *uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart0));

/**
 * @brief Creates a binary packet in the provided buffer.
 * @param buffer      Pointer to the destination buffer (should be at least payload_len + 4)
 * @param msg_id      The message ID
 * @param payload     Pointer to the source payload bytes
 * @param payload_len Length of the payload (max 255)
 * @return int        Total packet length on success, -1 on error
 */
int create_packet(uint8_t *buffer, uint8_t msg_id, const uint8_t *payload, uint8_t payload_len) {
    if (buffer == NULL || (payload == NULL && payload_len > 0)) {
        return -1;
    }

    uint8_t header = 0xAA;
    uint32_t checksum_sum = msg_id + payload_len;

    // Start filling the buffer
    buffer[0] = header;
    buffer[1] = msg_id;
    buffer[2] = payload_len;

    // Copy payload and calculate checksum
    for (uint8_t i = 0; i < payload_len; i++) {
        buffer[3 + i] = payload[i];
        checksum_sum += payload[i];
    }

    // Checksum: (msg_id + length + sum of payload) % 256
    uint8_t checksum = (uint8_t)(checksum_sum % 256);
    buffer[3 + payload_len] = checksum;

    return payload_len + PACKET_OVERHEAD;
}

/**
 * @brief Sends a protocol packet synchronously over UART.
 */
void send_packet_sync(const struct device *uart_dev, uint8_t msg_id, const uint8_t *payload, uint8_t payload_len) {
    uint8_t tx_buf[259];

    int total_len = create_packet(tx_buf, msg_id, payload, payload_len);

    if (total_len < 0) {
        return;
    }

    for (int i = 0; i < total_len; i++) {
        uart_poll_out(uart_dev, tx_buf[i]);
    }
}

// Test custom SHELL commands

static int cmd_gpu_set_time(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	struct timespec tp;

	sys_clock_gettime(SYS_CLOCK_REALTIME, &tp);

	send_packet_sync(uart_dev, 0x20, (const uint8_t *)&tp.tv_sec, sizeof(time_t));
	shell_print(sh, "Synced GPU with system time");

	return 0;
}

static int cmd_ping(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "pong");

	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(plajtime_gpu_subcommands,
	SHELL_CMD(set_time, NULL, "Set GPU time", cmd_gpu_set_time),
	SHELL_SUBCMD_SET_END /* Array terminated. */
);

SHELL_STATIC_SUBCMD_SET_CREATE(plajtime_subcommands,
	SHELL_CMD(gpu, &plajtime_gpu_subcommands, "GPU commands", NULL),
	SHELL_CMD(ping, NULL, "Ping", cmd_ping),
	SHELL_SUBCMD_SET_END /* Array terminated. */
);
SHELL_CMD_REGISTER(plajtime, &plajtime_subcommands, "PlajTime commands", NULL);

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

		if (ble_time_is_synced()) {
            struct bt_cts_time_format now;
            if (ble_time_get_current(&now) == 0) {
                printk("Display Clock: %04u-%02u-%02u %02u:%02u:%02u\n",
                       now.year, now.mon, now.mday,
                       now.hours, now.min, now.sec);
            }
        }

		k_msleep(SLEEP_TIME_MS);
	}
	return 0;
}
