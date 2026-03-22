#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/sys/util.h>

#include "include/indicator.h"

#define STRIP_NODE DT_ALIAS(ledstrip)

#if DT_NODE_HAS_PROP(DT_ALIAS(ledstrip), chain_length)
#define STRIP_NUM_PIXELS	DT_PROP(DT_ALIAS(ledstrip), chain_length)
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

// Neopixel indicators

int neopixel_configure() {
	int rc;

	if (device_is_ready(strip)) {
		printk("Found LED strip device %s", strip->name);
	} else {
		printk("LED strip device %s is not ready", strip->name);
		return 0;
	}

    printk("Displaying pattern on strip");
    for (size_t cursor = 0; cursor < ARRAY_SIZE(pixels); cursor++) {
        memcpy(&pixels[cursor], &colors[0], sizeof(struct led_rgb));
        k_msleep(100);
    }

    rc = led_strip_update_rgb(strip, pixels, STRIP_NUM_PIXELS);
    if (rc) {
        printk("couldn't update strip: %d", rc);
    }

    return 0;
}
