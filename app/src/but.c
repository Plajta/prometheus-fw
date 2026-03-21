#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#include "include/but.h"

/*
Buttons
*/

static const struct gpio_dt_spec button_spec = GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios);
static struct gpio_callback button_cb_data;

static void button_handler(const struct device *dev, struct gpio_callback *cb, uint32_t pins) {
    int val = gpio_pin_get_dt(&button_spec);
    if (val > 0) {
        printk("Button clicked!\n");
    }
}

int button_configure() {
    if (!gpio_is_ready_dt(&button_spec)) {
        return 1;
    }

    // Vynutíme PULL_UP přímo v kódu, i kdyby overlay selhal
    int ret = gpio_pin_configure_dt(&button_spec, GPIO_INPUT | GPIO_PULL_UP);
    if (ret != 0) return 1;

    printk("Provadim rucni test pinu %d...\n", button_spec.pin);
    
    // Přečteme pin 5x po sobě
    for(int i = 0; i < 5; i++) {
        int raw_val = gpio_pin_get_raw(button_spec.port, button_spec.pin);
        int logical_val = gpio_pin_get_dt(&button_spec);
        printk("Pokus %d: Raw=%d, Logical=%d\n", i, raw_val, logical_val);
        k_msleep(500);
    }

    //int ret;
    ret = gpio_pin_configure_dt(&button_spec, GPIO_INPUT);
    if (ret != 0) {
        return 1;
    }

    // Interrupt configuration
    ret = gpio_pin_interrupt_configure_dt(&button_spec, GPIO_INT_EDGE_TO_ACTIVE);
    if (ret != 0) {
        return 1;
    }

    gpio_init_callback(&button_cb_data, button_handler, BIT(button_spec.pin));
    gpio_add_callback(button_spec.port, &button_cb_data);

    printk("Button sensor active\n");
    return 0;
}