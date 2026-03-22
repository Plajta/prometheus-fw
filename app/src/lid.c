#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#include <zephyr/device.h>

#include <zephyr/bluetooth/services/cts.h>

#include "include/lid.h"
#include "include/ble.h"
#include "include/pill_alarm.h"

/*
Built-in hall sensors
*/

// Hall sensors
#define NUM_LIDS 6

static struct lid_config lids[NUM_LIDS] = {
    { .gpio = GPIO_DT_SPEC_GET(DT_ALIAS(hall0), gpios), .day = 1, .phase = 0, .name = "Tue Morning" },
    { .gpio = GPIO_DT_SPEC_GET(DT_ALIAS(hall1), gpios), .day = 0, .phase = 1, .name = "Mon Evening" },
    { .gpio = GPIO_DT_SPEC_GET(DT_ALIAS(hall2), gpios), .day = 0, .phase = 0, .name = "Mon Morning" },
    { .gpio = GPIO_DT_SPEC_GET(DT_ALIAS(hall3), gpios), .day = 1, .phase = 1, .name = "Tue Evening" },
    { .gpio = GPIO_DT_SPEC_GET(DT_ALIAS(hall4), gpios), .day = 2, .phase = 1, .name = "Wed Evening" },
    { .gpio = GPIO_DT_SPEC_GET(DT_ALIAS(hall5), gpios), .day = 2, .phase = 0, .name = "Wed Morning" },
};

static struct gpio_callback hall_cb_data[NUM_LIDS];
static const struct lid_config *currently_open_lid = NULL;
static uint8_t open_mask = 0;

bool is_correct_lid_open(void)
{
    if (!currently_open_lid) return false;

    struct bt_cts_time_format current_time;
    if (ble_time_get_current(&current_time) != 0) return false;

    uint8_t current_phase = (current_time.hours < 12) ? 0 : 1;
    uint8_t current_day = current_time.wday - 1;

    return (currently_open_lid->day == current_day && currently_open_lid->phase == current_phase);
}

void get_lid_status(struct lid_status *status)
{
    status->open_mask = open_mask;
    status->count = 0;
    for (int i = 0; i < NUM_LIDS; i++) {
        if (open_mask & (1 << i)) {
            status->count++;
        }
    }
}

bool is_specific_lid_open(uint8_t day, uint8_t phase)
{
    for (int i = 0; i < NUM_LIDS; i++) {
        if (lids[i].day == day && lids[i].phase == phase) {
            return (open_mask & (1 << i)) != 0;
        }
    }
    return false;
}

static void check_lid_opening(const struct lid_config *lid)
{
    struct bt_cts_time_format current_time;
    if (ble_time_get_current(&current_time) != 0) {
        printk("Lid Opened: %s (Warning: time not synced!)\n", lid->name);
        return;
    }

    uint8_t current_phase = (current_time.hours < 12) ? 0 : 1;
    uint8_t current_day = current_time.wday - 1;

    if (lid->day == current_day && lid->phase == current_phase) {
        printk("Correct Lid Opened: %s at correct time\n", lid->name);
        set_pill_state_bit(lid->day, lid->phase, true);
    } else {
        printk("WRONG LID OPENED: %s (Expected Day %u Phase %u, Got Day %u Phase %u)\n",
               lid->name, current_day, current_phase, lid->day, lid->phase);
    }
}

extern void pill_alarm_lid_changed(void);

static void hall_handler(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
    // Find which lid this is
    for (int i = 0; i < NUM_LIDS; i++) {
        if (BIT(lids[i].gpio.pin) & pins) {
            bool opened = !gpio_pin_get_dt(&lids[i].gpio); // Active LOW means 0 is magnet away (opened)
            if (opened) {
                open_mask |= (1 << i);
                printk("Lid Opened: %s\n", lids[i].name);
                check_lid_opening(&lids[i]);
            } else {
                open_mask &= ~(1 << i);
                printk("Lid Closed: %s\n", lids[i].name);
            }
            pill_alarm_lid_changed();
            break;
        }
    }
}


int hall_configure() {
    for (int i = 0; i < NUM_LIDS; i++) {
        if (!gpio_is_ready_dt(&lids[i].gpio)) {
            printk("Error: GPIO pin for lid %s not ready\n", lids[i].name);
            return 1;
        }

        int ret = gpio_pin_configure_dt(&lids[i].gpio, GPIO_INPUT);
        if (ret != 0) return 1;

        gpio_pin_interrupt_configure_dt(&lids[i].gpio, GPIO_INT_EDGE_BOTH);
        gpio_init_callback(&hall_cb_data[i], hall_handler, BIT(lids[i].gpio.pin));
        gpio_add_callback(lids[i].gpio.port, &hall_cb_data[i]);
    }

    printk("All lids configured\n");
    return 0;
}
