#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>

#include "include/lid.h"

/*
Built-in hall sensors + Neopixel indicators
*/

#define STRIP_NODE DT_ALIAS(led_strip)
#define STRIP_NUM_LEDS DT_PROP(STRIP_NODE, chain_length)
#define STRIP_NUM_LEDS DT_PROP(STRIP_NODE, chain_length)

struct led_rgb pixels[STRIP_NUM_LEDS];
static const struct led_rgb colors[] = {
    {.r = 0x20, .g = 0x00, .b = 0x00}, // Red
    {.r = 0x00, .g = 0x20, .b = 0x00}  // Green
};

static const struct gpio_dt_spec hall_spec = GPIO_DT_SPEC_GET(DT_ALIAS(hall0), gpios);
static struct gpio_callback hall_cb_data;
static const struct device *strip = DEVICE_DT_GET(STRIP_NODE);

// Hall sensors

static void hall_handler(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
    if (gpio_pin_get_dt(&hall_spec)) {
        printk("Magnet detected\n");
    } else {
        printk("Magnet away :(\n");
    }
}

int hall_configure() {
    if (!gpio_is_ready_dt(&hall_spec)) {
        printk("Error: GPIO pin for Hall sensor not ready\n");
        return 1;
    }

    // Pin configuration
    int ret = gpio_pin_configure_dt(&hall_spec, GPIO_INPUT);
    if (ret != 0) {
        return 1;
    }

    // Interrupt configuration
    gpio_pin_interrupt_configure_dt(&hall_spec, GPIO_INT_EDGE_BOTH);

    // Callback setup
    gpio_init_callback(&hall_cb_data, hall_handler, BIT(hall_spec.pin));
    gpio_add_callback(hall_spec.port, &hall_cb_data);

    printk("Hall sensor active\n");
    return 0;
}

// Neopixel indicators

int neopixel_configure() {
    if (!device_is_ready(strip)) {
        printk("LED not ready\n");
        return 1;
    }

    printk("Setting up Neopixel board... n-leds: %d\n", STRIP_NUM_LEDS);

    // Set everything to red
    for (size_t i = 0; i < STRIP_NUM_LEDS; i++) {
        memcpy(&pixels[i], &colors[0], sizeof(struct led_rgb));
    }

    int err = led_strip_update_rgb(strip, pixels, STRIP_NUM_LEDS);
    if (err) {
        printk("Error writing colors on strip: %d\n", err);
    }

    k_msleep(1000);

    return 0;
}