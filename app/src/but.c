#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#include "include/but.h"
#include "include/pill_alarm.h"

/*
Buttons
*/

static const struct gpio_dt_spec button_spec = GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios);
static struct gpio_callback button_cb_data;

static void button_handler(const struct device *dev, struct gpio_callback *cb, uint32_t pins) {
    int val = gpio_pin_get_dt(&button_spec);
    if (val > 0) {
        printk("Button clicked!\n");
        pill_alarm_button_pressed();
    }
}

int button_configure() {
    if (!gpio_is_ready_dt(&button_spec)) {
        return 1;
    }

    // Vynutíme PULL_UP přímo v kódu, i kdyby overlay zlobil
    int ret = gpio_pin_configure_dt(&button_spec, GPIO_INPUT | GPIO_PULL_UP);
    if (ret != 0) return 1;

    // Interrupt configuration
    ret = gpio_pin_interrupt_configure_dt(&button_spec, GPIO_INT_EDGE_TO_ACTIVE);
    if (ret != 0) {
        return 1;
    }

    gpio_init_callback(&button_cb_data, button_handler, BIT(button_spec.pin));
    gpio_add_callback(button_spec.port, &button_cb_data);
    return 0;
}
