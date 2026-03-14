#pragma once

#include <zephyr/kernel.h>
#include <zephyr/device.h>

void send_packet_sync(const struct device *uart_dev, uint8_t msg_id, const uint8_t *payload, uint8_t payload_len);
