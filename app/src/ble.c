#include "zephyr/sys/clock.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/uuid.h>
#include <time.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/device.h>

#include "include/ble.h"
#include "include/alarm.h"
#include "include/pill_alarm.h"

#define BT_UUID_PROMETHEUS_SVC_VAL 0x2000
#define BT_UUID_PROMETHEUS_ALARM_REPETITION_PERIOD_VAL 0x2001
#define BT_UUID_PROMETHEUS_MORNING_ALARM_TIME_VAL 0x2002
#define BT_UUID_PROMETHEUS_EVENING_ALARM_TIME_VAL 0x2003
#define BT_UUID_PROMETHEUS_PILL_STATE_VAL 0x2004
#define BT_UUID_PROMETHEUS_FIND_DEVICE_VAL 0x2005
#define BT_UUID_PROMETHEUS_QUIET_DND_STUFF_VAL 0x2006

/* --- Private Variables --- */
static int64_t unix_ms_ref = 0;
static bool notify_enabled = false;
static struct k_work_delayable adv_restart_work;
static struct bt_uuid_16 prometheus_svc_uuid = BT_UUID_INIT_16(BT_UUID_PROMETHEUS_SVC_VAL);
static struct bt_uuid_16 prometheus_alarm_repetition_period_uuid = BT_UUID_INIT_16(BT_UUID_PROMETHEUS_ALARM_REPETITION_PERIOD_VAL);
static struct bt_uuid_16 prometheus_morning_alarm_time_uuid = BT_UUID_INIT_16(BT_UUID_PROMETHEUS_MORNING_ALARM_TIME_VAL);
static struct bt_uuid_16 prometheus_evening_alarm_time_uuid = BT_UUID_INIT_16(BT_UUID_PROMETHEUS_EVENING_ALARM_TIME_VAL);
static struct bt_uuid_16 prometheus_pill_state_uuid = BT_UUID_INIT_16(BT_UUID_PROMETHEUS_PILL_STATE_VAL);
static struct bt_uuid_16 prometheus_find_device_uuid = BT_UUID_INIT_16(BT_UUID_PROMETHEUS_FIND_DEVICE_VAL);
static struct bt_uuid_16 prometheus_quiet_dnd_stuff_uuid = BT_UUID_INIT_16(BT_UUID_PROMETHEUS_QUIET_DND_STUFF_VAL);

/* --- Advertising Data --- */
static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
    BT_DATA_BYTES(BT_DATA_UUID16_ALL, BT_UUID_16_ENCODE(BT_UUID_CTS_VAL), BT_UUID_16_ENCODE(BT_UUID_PROMETHEUS_SVC_VAL)),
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

static ssize_t write_alarm_repetition_period(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf, uint16_t len, uint16_t offset, uint8_t flags)
{
    if (len != 4) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    const uint32_t *data = (const uint32_t *)buf;
    alarm_repetition_period = *data;

    printk("Alarm repetition period set: %u seconds\n", alarm_repetition_period);
    return len;
}

static ssize_t write_morning_pilltime(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf, uint16_t len, uint16_t offset, uint8_t flags)
{
    if (len != 2) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    const uint8_t *data = (const uint8_t *)buf;
    main_pill_alarms.morning.hours = data[0];
    main_pill_alarms.morning.minutes = data[1];

    printk("Morning alarm set: %02u:%02u\n", main_pill_alarms.morning.hours, main_pill_alarms.morning.minutes);
    schedule_pill_alarm();
    return len;
}

static ssize_t write_evening_pilltime(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf, uint16_t len, uint16_t offset, uint8_t flags)
{
    if (len != 2) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    const uint8_t *data = (const uint8_t *)buf;
    main_pill_alarms.evening.hours = data[0];
    main_pill_alarms.evening.minutes = data[1];

    printk("Evening alarm set: %02u:%02u\n", main_pill_alarms.evening.hours, main_pill_alarms.evening.minutes);
    schedule_pill_alarm();
    return len;
}

static ssize_t read_pill_state(struct bt_conn *conn, const struct bt_gatt_attr *attr, void *buf, uint16_t len, uint16_t offset)
{
    return bt_gatt_attr_read(conn, attr, buf, len, offset, &pill_state, sizeof(pill_state));
}

static ssize_t write_pill_state(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf, uint16_t len, uint16_t offset, uint8_t flags)
{
    if (len != 2) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    const uint16_t *data = (const uint16_t *)buf;
    pill_state = *data;
    printk("Pill state updated via BLE: 0x%04x\n", pill_state);
    return len;
}

static void pill_state_ccc_cfg_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
    printk("Pill state notification %s\n", (value == BT_GATT_CCC_NOTIFY) ? "enabled" : "disabled");
}

static ssize_t write_find_device(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf, uint16_t len, uint16_t offset, uint8_t flags)
{
    printk("FIND DEVICE TRIGGERED\n");
    return len;
}

static ssize_t read_dnd(struct bt_conn *conn, const struct bt_gatt_attr *attr, void *buf, uint16_t len, uint16_t offset)
{
    uint8_t dnd_val = do_not_disturb ? 1 : 0;
    return bt_gatt_attr_read(conn, attr, buf, len, offset, &dnd_val, sizeof(dnd_val));
}

static ssize_t write_dnd(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf, uint16_t len, uint16_t offset, uint8_t flags)
{
    if (len != 1) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    const uint8_t *data = (const uint8_t *)buf;
    do_not_disturb = !(*data != 0);
    printk("Do Not Disturb updated: %s\n", do_not_disturb ? "ON" : "OFF");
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

BT_GATT_SERVICE_DEFINE(prometheus_svc,
	BT_GATT_PRIMARY_SERVICE(&prometheus_svc_uuid),
	BT_GATT_CHARACTERISTIC(&prometheus_alarm_repetition_period_uuid.uuid, BT_GATT_CHRC_WRITE, BT_GATT_PERM_WRITE, NULL, write_alarm_repetition_period, NULL), // Could use BT_GATT_CUD for the name, but not RN
	BT_GATT_CHARACTERISTIC(&prometheus_morning_alarm_time_uuid.uuid, BT_GATT_CHRC_WRITE, BT_GATT_PERM_WRITE, NULL, write_morning_pilltime, NULL),
	BT_GATT_CHARACTERISTIC(&prometheus_evening_alarm_time_uuid.uuid, BT_GATT_CHRC_WRITE, BT_GATT_PERM_WRITE, NULL, write_evening_pilltime, NULL),
	BT_GATT_CHARACTERISTIC(&prometheus_pill_state_uuid.uuid, BT_GATT_CHRC_READ | BT_GATT_CHRC_WRITE | BT_GATT_CHRC_NOTIFY, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE, read_pill_state, write_pill_state, NULL),
	BT_GATT_CCC(pill_state_ccc_cfg_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
	BT_GATT_CHARACTERISTIC(&prometheus_find_device_uuid.uuid, BT_GATT_CHRC_WRITE, BT_GATT_PERM_WRITE, NULL, write_find_device, NULL),
	BT_GATT_CHARACTERISTIC(&prometheus_quiet_dnd_stuff_uuid.uuid, BT_GATT_CHRC_READ | BT_GATT_CHRC_WRITE, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE, read_dnd, write_dnd, NULL),
);

static ssize_t read_temperature(struct bt_conn *conn, const struct bt_gatt_attr *attr, void *buf, uint16_t len, uint16_t offset)
{
    const struct device *const temp_dev = DEVICE_DT_GET_ANY(nordic_nrf_temp);
    struct sensor_value temp_val;
    int16_t temperature;
    int err;

    if (!device_is_ready(temp_dev)) {
        printk("Temperature sensor not ready\n");
        return BT_GATT_ERR(BT_ATT_ERR_UNLIKELY);
    }

    err = sensor_sample_fetch(temp_dev);
    if (err) {
        printk("Failed to fetch temperature sample (%d)\n", err);
        return BT_GATT_ERR(BT_ATT_ERR_UNLIKELY);
    }

    err = sensor_channel_get(temp_dev, SENSOR_CHAN_DIE_TEMP, &temp_val);
    if (err) {
        printk("Failed to get temperature channel (%d)\n", err);
        return BT_GATT_ERR(BT_ATT_ERR_UNLIKELY);
    }

    // Units: 0.01 degrees Celsius
    temperature = (int16_t)(temp_val.val1 * 100 + temp_val.val2 / 10000);

    return bt_gatt_attr_read(conn, attr, buf, len, offset, &temperature, sizeof(temperature));
}

static void temp_ccc_cfg_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
	printk("Temperature notification %s\n", (value == BT_GATT_CCC_NOTIFY) ? "enabled" : "disabled");
}

BT_GATT_SERVICE_DEFINE(environment_svc,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_ESS),
    BT_GATT_CHARACTERISTIC(BT_UUID_TEMPERATURE, BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY, BT_GATT_PERM_READ, read_temperature, NULL, NULL),
    BT_GATT_CCC(temp_ccc_cfg_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
);

static ssize_t read_battery_level(struct bt_conn *conn, const struct bt_gatt_attr *attr, void *buf, uint16_t len, uint16_t offset)
{
    uint8_t battery_level = 67;
    return bt_gatt_attr_read(conn, attr, buf, len, offset, &battery_level, sizeof(battery_level));
}

BT_GATT_SERVICE_DEFINE(batt_svc,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_BAS),
    BT_GATT_CHARACTERISTIC(BT_UUID_BAS_BATTERY_LEVEL, BT_GATT_CHRC_READ, BT_GATT_PERM_READ, read_battery_level, NULL, NULL),
);

void ble_temp_notify(void)
{
    const struct device *const temp_dev = DEVICE_DT_GET_ANY(nordic_nrf_temp);
    struct sensor_value temp_val;
    int16_t temperature;

    if (!device_is_ready(temp_dev)) {
        return;
    }

    if (sensor_sample_fetch(temp_dev) != 0) {
        return;
    }

    if (sensor_channel_get(temp_dev, SENSOR_CHAN_DIE_TEMP, &temp_val) != 0) {
        return;
    }

    // Units: 0.01 degrees Celsius
    temperature = (int16_t)(temp_val.val1 * 100 + temp_val.val2 / 10000);

    bt_gatt_notify(NULL, &environment_svc.attrs[2], &temperature, sizeof(temperature));
}

void ble_pill_state_notify(void)
{
	bt_gatt_notify(NULL, &prometheus_svc.attrs[8], &pill_state, sizeof(pill_state));
}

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
