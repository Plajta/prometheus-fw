#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>

#include "include/lid.h"

/*
Built-in hall sensors + Neopixel indicators
*/

#define STRIP_NODE DT_ALIAS(ledstrip)

#if DT_NODE_HAS_PROP(DT_ALIAS(ledstrip), chain_length)
#define STRIP_NUM_PIXELS DT_PROP(DT_ALIAS(ledstrip), chain_length)
#else
#error Unable to determine length of LED strip
#endif

#define DELAY_TIME K_MSEC(CONFIG_SAMPLE_LED_UPDATE_DELAY)
#define RGB(_r, _g, _b) { .r = (_r), .g = (_g), .b = (_b) }

static const struct led_rgb colors[] = {
	RGB(0x20, 0x00, 0x00), /* red */
	RGB(0x00, 0x20, 0x00), /* green */
	RGB(0x00, 0x00, 0x20), /* blue */
};

static struct led_rgb pixels[STRIP_NUM_PIXELS];
static const struct device *const strip = DEVICE_DT_GET(STRIP_NODE);

static const struct gpio_dt_spec hall_spec = GPIO_DT_SPEC_GET(DT_ALIAS(hall0), gpios);
static struct gpio_callback hall_cb_data;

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
    int rc;

    if (device_is_ready(strip)) {
		printk("Found LED strip device %s\n", strip->name);
	} else {
		printk("LED strip device %s is not ready\n", strip->name);
		return 0;
	}

    printk("Setting up Neopixel board... n-leds: %d\n", STRIP_NUM_PIXELS);

    // Set everything to red
    for (size_t i = 0; i < STRIP_NUM_PIXELS; i++) {
        //memset(&pixels, 0x00, sizeof(pixels));
        //memcpy(&pixels[i], &colors[0], sizeof(struct led_rgb));

        pixels[i] = colors[0];
    }

    rc = led_strip_update_rgb(strip, pixels, STRIP_NUM_PIXELS);
    if (rc) {
        printk("Error writing colors on strip: %d\n", rc);
    }

    k_msleep(1000);

    return 0;
}
