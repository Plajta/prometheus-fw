#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>
#include "include/alarm.h"
#include "include/ble.h"

#define MAX_ALARMS 10

static struct alarm_entry alarms[MAX_ALARMS];
static struct k_mutex alarms_mutex;
static struct k_timer alarm_timer;
static struct k_work alarm_work;

static void recalculate_timer(void)
{
	int64_t now_ms = ble_time_get_unix_ms();
	uint32_t nearest_timestamp = 0;
	bool found = false;

	k_mutex_lock(&alarms_mutex, K_FOREVER);

	for (int i = 0; i < MAX_ALARMS; i++) {
		if (alarms[i].active) {
			if (!found || alarms[i].timestamp < nearest_timestamp) {
				nearest_timestamp = alarms[i].timestamp;
				found = true;
			}
		}
	}

	if (found) {
		int64_t nearest_ms = (int64_t)nearest_timestamp * 1000;
		int64_t delay_ms = nearest_ms - now_ms;

		if (delay_ms <= 0) {
			/* Already passed or now, trigger immediately */
			k_work_submit(&alarm_work);
		} else {
			k_timer_start(&alarm_timer, K_MSEC(delay_ms), K_NO_WAIT);
			printk("Alarm timer set for %lld ms from now\n", delay_ms);
		}
	} else {
		k_timer_stop(&alarm_timer);
	}

	k_mutex_unlock(&alarms_mutex);
}

static void alarm_timer_handler(struct k_timer *timer)
{
	k_work_submit(&alarm_work);
}

static void alarm_work_handler(struct k_work *work)
{
	int64_t now_ms = ble_time_get_unix_ms();

	k_mutex_lock(&alarms_mutex, K_FOREVER);

	for (int i = 0; i < MAX_ALARMS; i++) {
		if (alarms[i].active && (int64_t)alarms[i].timestamp * 1000 <= now_ms) {
			alarms[i].active = false;
			
			/* Call callback outside of mutex or ensure it doesn't deadlock */
			alarm_callback_t cb = alarms[i].cb;
			void *user_data = alarms[i].user_data;
			
			if (cb) {
				/* We drop mutex during callback to avoid deadlocks if callback calls alarm_set */
				k_mutex_unlock(&alarms_mutex);
				cb(user_data);
				k_mutex_lock(&alarms_mutex, K_FOREVER);
			}
		}
	}

	k_mutex_unlock(&alarms_mutex);
	recalculate_timer();
}

int alarm_set(uint32_t timestamp, alarm_callback_t cb, void *user_data)
{
	int ret = -ENOMEM;

	k_mutex_lock(&alarms_mutex, K_FOREVER);

	for (int i = 0; i < MAX_ALARMS; i++) {
		if (!alarms[i].active) {
			alarms[i].timestamp = timestamp;
			alarms[i].cb = cb;
			alarms[i].user_data = user_data;
			alarms[i].active = true;
			ret = 0;
			break;
		}
	}

	k_mutex_unlock(&alarms_mutex);

	if (ret == 0) {
		recalculate_timer();
	}

	return ret;
}

void alarm_cancel(alarm_callback_t cb)
{
	k_mutex_lock(&alarms_mutex, K_FOREVER);

	bool found = false;
	for (int i = 0; i < MAX_ALARMS; i++) {
		if (alarms[i].active && alarms[i].cb == cb) {
			alarms[i].active = false;
			found = true;
		}
	}

	k_mutex_unlock(&alarms_mutex);

	if (found) {
		recalculate_timer();
	}
}

void alarm_time_sync_event(void)
{
	printk("Alarm: Time sync event received, recalculating...\n");
	recalculate_timer();
}

void alarm_init(void)
{
	k_mutex_init(&alarms_mutex);
	k_timer_init(&alarm_timer, alarm_timer_handler, NULL);
	k_work_init(&alarm_work, alarm_work_handler);

	for (int i = 0; i < MAX_ALARMS; i++) {
		alarms[i].active = false;
	}
}
