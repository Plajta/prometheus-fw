#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include "protocol.h"

#define MAX_PAYLOAD_SIZE 255
#define PACKET_OVERHEAD  4  // Header(1) + ID(1) + Len(1) + Checksum(1)

/**
 * @brief Creates a binary packet in the provided buffer.
 * @param buffer      Pointer to the destination buffer (should be at least payload_len + 4)
 * @param msg_id      The message ID
 * @param payload     Pointer to the source payload bytes
 * @param payload_len Length of the payload (max 255)
 * @return int        Total packet length on success, -1 on error
 */
static int create_packet(uint8_t *buffer, uint8_t msg_id, const uint8_t *payload, uint8_t payload_len) {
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
