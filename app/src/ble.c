#include "zephyr/sys/clock.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/uuid.h>
#include <time.h>
#include <zephyr/bluetooth/gatt.h>

#include "include/ble.h"
#include "include/alarm.h"
#include "include/pill_alarm.h"

#define BT_UUID_MUSIC_SVC_VAL \
    BT_UUID_128_ENCODE(0x622926b6, 0x8217, 0x44a1, 0x9ecc, 0x350ceccc5152)
#define BT_UUID_MUSIC_SVC_TRACK_NAME_VAL \
    BT_UUID_128_ENCODE(0x1800a742, 0xbb98, 0x47ea, 0x9769, 0x420668f565fc)
#define BT_UUID_MUSIC_SVC_ALBUM_NAME_VAL \
    BT_UUID_128_ENCODE(0x84d86d53, 0x0bdd, 0x463f, 0x96e2, 0x4c60a551dab2)

/* --- Private Variables --- */
static int64_t unix_ms_ref = 0;
static bool notify_enabled = false;
static struct k_work_delayable adv_restart_work;
static struct bt_uuid_128 music_svc_uuid = BT_UUID_INIT_128(BT_UUID_MUSIC_SVC_VAL);
static struct bt_uuid_128 music_svc_track_name_uuid = BT_UUID_INIT_128(BT_UUID_MUSIC_SVC_TRACK_NAME_VAL);
static struct bt_uuid_128 music_svc_album_name_uuid = BT_UUID_INIT_128(BT_UUID_MUSIC_SVC_ALBUM_NAME_VAL);

/* --- Advertising Data --- */
static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
    BT_DATA_BYTES(BT_DATA_UUID16_SOME, BT_UUID_16_ENCODE(BT_UUID_CTS_VAL)),
};

static const struct bt_data sd[] = {
    BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

extern const struct device *uart_dev;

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

	printk("Synced GPU with system time\n");

    unix_ms_ref = unix_ms - k_uptime_get();
    printk("BLE Time Synced!\n");

	alarm_time_sync_event();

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

static ssize_t write_morning_pilltime(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf, uint16_t len, uint16_t offset, uint8_t flags)
{
    if (len != 2) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    const uint8_t *data = (const uint8_t *)buf;
    main_pill_alarms.morning.hours = data[1];
    main_pill_alarms.morning.minutes = data[0];

    printk("Morning alarm set: %02u:%02u\n", main_pill_alarms.morning.hours, main_pill_alarms.morning.minutes);
    schedule_pill_alarm(&main_pill_alarms);
    return len;
}

static ssize_t write_evening_pilltime(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf, uint16_t len, uint16_t offset, uint8_t flags)
{
    if (len != 2) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    const uint8_t *data = (const uint8_t *)buf;
    main_pill_alarms.evening.hours = data[1];
    main_pill_alarms.evening.minutes = data[0];

    printk("Evening alarm set: %02u:%02u\n", main_pill_alarms.evening.hours, main_pill_alarms.evening.minutes);
    schedule_pill_alarm(&main_pill_alarms);
    return len;
}

/* --- Connection Callbacks --- */
static void connected(struct bt_conn *conn, uint8_t err)
{
    if (err) {
        printk("Connection failed (err 0x%02x)\n", err);
    } else {
        printk("Connected to phone\n");
    }
}

static void adv_restart_handler(struct k_work *work)
{
    int err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
    if (err) {
        printk("Advertising failed to restart (err %d)\n", err);
    } else {
        printk("Advertising restarted.\n");
    }
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    printk("Disconnected (reason 0x%02x)\n", reason);
    k_work_reschedule(&adv_restart_work, K_MSEC(100));
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
    .connected = connected,
    .disconnected = disconnected,
    // maybe use recycled insead of k_work_reschedule in disconnected
};

BT_GATT_SERVICE_DEFINE(music_svc,
	BT_GATT_PRIMARY_SERVICE(&music_svc_uuid),
	BT_GATT_CHARACTERISTIC(&music_svc_track_name_uuid.uuid, BT_GATT_CHRC_WRITE, BT_GATT_PERM_WRITE, NULL, write_morning_pilltime, NULL), // Could use BT_GATT_CUD for the name, but not RN
	BT_GATT_CHARACTERISTIC(&music_svc_album_name_uuid.uuid, BT_GATT_CHRC_WRITE, BT_GATT_PERM_WRITE, NULL, write_evening_pilltime, NULL),
);

/* --- Public Functions --- */

int64_t ble_time_get_unix_ms(void)
{
	return unix_ms_ref + k_uptime_get();
}

int ble_time_get_current(struct bt_cts_time_format *cts_time)
{
    return bt_cts_fill_current_cts_time(cts_time);
}

int ble_time_init(void)
{
    int err;

    k_work_init_delayable(&adv_restart_work, adv_restart_handler);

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
