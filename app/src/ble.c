#include "ble.h"
#include "zephyr/sys/clock.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/posix/time.h>

/* --- Private Variables --- */
static int64_t unix_ms_ref = 0;
static bool notify_enabled = false;

/* --- Advertising Data --- */
static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
    BT_DATA_BYTES(BT_DATA_UUID16_ALL, BT_UUID_16_ENCODE(BT_UUID_CTS_VAL)),
};

static const struct bt_data sd[] = {
    BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

/* --- CTS Callbacks --- */
static int bt_cts_cts_time_write(struct bt_cts_time_format *cts_time)
{
    int64_t unix_ms;
    int err = bt_cts_time_to_unix_ms(cts_time, &unix_ms);

    if (err) {
        printk("Failed to convert time (err %d)\n", err);
        return err;
    }

    static struct timespec tp;

    tp.tv_sec = unix_ms/1000;
    tp.tv_nsec = (unix_ms % 1000) * 1000000;

	sys_clock_settime(SYS_CLOCK_REALTIME, &tp);

    unix_ms_ref = unix_ms - k_uptime_get();
    printk("BLE Time Synced!\n");
    return 0;
}

static int bt_cts_fill_current_cts_time(struct bt_cts_time_format *cts_time)
{
    int64_t unix_ms = unix_ms_ref + k_uptime_get();
    return bt_cts_time_from_unix_ms(cts_time, unix_ms);
}

static void bt_cts_notification_changed(bool enabled)
{
    notify_enabled = enabled;
    printk("CTS Notifications %s\n", enabled ? "enabled" : "disabled");
}


static const struct bt_cts_cb cts_cb = {
    .cts_time_write = bt_cts_cts_time_write,
    .fill_current_cts_time = bt_cts_fill_current_cts_time,
    .notification_changed = bt_cts_notification_changed,
};


/* --- Connection Callbacks --- */
static void connected(struct bt_conn *conn, uint8_t err)
{
    if (err) {
        printk("Connection failed (err 0x%02x)\n", err);
    } else {
        printk("Connected to phone\n");
    }
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    printk("Disconnected (reason 0x%02x)\n", reason);
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
    .connected = connected,
    .disconnected = disconnected,
};

/* --- Public Functions --- */

int ble_time_get_current(struct bt_cts_time_format *cts_time)
{
    return bt_cts_fill_current_cts_time(cts_time);
}

int ble_time_init(void)
{
    int err;

    err = bt_enable(NULL);
    if (err) {
        printk("Bluetooth init failed (err %d)\n", err);
        return err;
    }

    bt_cts_init(&cts_cb);

    err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
    if (err) {
        printk("Advertising failed (err %d)\n", err);
        return err;
    }

    printk("BLE Initialized and Advertising.\n");
    return 0;
}

/* Add this public function at the bottom of the file */
void ble_time_notify(void)
{
    if (notify_enabled) {
        /* You can change the reason, but MANUAL is fine for a demo */
        bt_cts_send_notification(BT_CTS_UPDATE_REASON_MANUAL);
    }
}
