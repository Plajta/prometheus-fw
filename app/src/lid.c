#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/device.h>

#include "include/lid.h"

/*
Built-in hall sensors
*/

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