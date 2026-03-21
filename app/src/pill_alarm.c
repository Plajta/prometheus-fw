#include <zephyr/kernel.h>
#include "include/pill_alarm.h"
#include "include/alarm.h"
#include "include/ble.h"

struct pill_alarm_daytimes main_pill_alarms = {
	.morning = { .hours = 8, .minutes = 0 },
	.evening = { .hours = 20, .minutes = 0 },
};

enum batch_of_day {
    MORNING_BATCH,
    EVENING_BATCH
};

struct pill_alarm_config {
    enum batch_of_day n_batch_of_day;
};

static void pill_alarm_callback(void *user_data)
{
	uint32_t ts = (uint32_t)(uintptr_t)user_data;
	printk("\n*** PILL ALARM TRIGGERED for timestamp %u ***\n", ts);
}

void schedule_pill_alarm()
{
	int64_t now_ms = ble_time_get_unix_ms();
	uint32_t now_s = (uint32_t)(now_ms / 1000);

	// Find the start of the current day in seconds (Unix time)
	uint32_t start_of_day = (now_s / 86400) * 86400;

	uint32_t morning_s = start_of_day + (main_pill_alarms.morning.hours * 3600) + (main_pill_alarms.morning.minutes * 60);
	uint32_t evening_s = start_of_day + (main_pill_alarms.evening.hours * 3600) + (main_pill_alarms.evening.minutes * 60);

	uint32_t next_alarm_s;

	if (now_s < morning_s) {
		next_alarm_s = morning_s;
	} else if (now_s < evening_s) {
		next_alarm_s = evening_s;
	} else {
		// Both passed today, schedule for tomorrow morning
		next_alarm_s = morning_s + 86400;
	}

	printk("Scheduling next pill alarm for timestamp %u (in %u seconds)\n",
		   next_alarm_s, next_alarm_s - now_s);

	alarm_cancel(pill_alarm_callback);
	alarm_set(next_alarm_s, pill_alarm_callback, (void *)(uintptr_t)next_alarm_s);
}
