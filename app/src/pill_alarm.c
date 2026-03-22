#include <zephyr/kernel.h>
#include "include/pill_alarm.h"
#include "include/alarm.h"
#include "include/ble.h"
#include "include/lid.h"

// Buzzer Thread Setup
#define BUZZER_STACK_SIZE 1024
#define BUZZER_PRIORITY 5

K_SEM_DEFINE(buzzer_sem, 0, 1);

static volatile bool alarm_ringing = false;
static volatile bool alarm_cancelled = false;
static struct pill_alarm_config *current_active_config = NULL;

static volatile bool snooze_requested = false;

static struct pill_alarm_config morning_config = { .n_batch_of_day = MORNING_BATCH };
static struct pill_alarm_config evening_config = { .n_batch_of_day = EVENING_BATCH };

static void buzzer_play_async(void)
{
	k_sem_give(&buzzer_sem);
}

static void pill_alarm_callback(void *user_data)
{
	struct pill_alarm_config *config = (struct pill_alarm_config *)user_data;
	current_active_config = config;
	snooze_requested = false;

	printk("\n*** PILL ALARM TRIGGERED for %s ***\n",
		   (config->n_batch_of_day == MORNING_BATCH) ? "Morning" : "Evening");

	// Start buzzer here if not in DND
	if (!do_not_disturb) {
		buzzer_play_async();
	}
}

static void buzzer_thread_fn(void *p1, void *p2, void *p3)
{
	while (1) {
		k_sem_take(&buzzer_sem, K_FOREVER);

		alarm_ringing = true;
		alarm_cancelled = false;
		int64_t start_time = k_uptime_get();

		printk("Buzzer thread: Starting obnoxious alarm loop\n");

		while (k_uptime_get() - start_time < 60000) { // 1 minute loop
			if (alarm_cancelled || snooze_requested) break;

			struct lid_status status;
			get_lid_status(&status);

			struct bt_cts_time_format current_time;
			uint8_t day = 0;
			if (ble_time_get_current(&current_time) == 0) {
				day = current_time.wday - 1;
			}

			if (status.count > 1) {
				// MORE THAN ONE LID OPEN: VERY OBNOXIOUS
				printk("!!! OBNOXIOUS: Multiple lids open! !!!\n");
				// buzzer_play_obnoxious();
				k_msleep(100);
			} else if (status.count == 1) {
				if (is_specific_lid_open(day, current_active_config->n_batch_of_day)) {
					// Correct lid open
					// buzzer_play_waiting();
					k_msleep(500);
				} else {
					// Wrong lid open
					printk("!!! OBNOXIOUS: Wrong lid open! !!!\n");
					k_msleep(200);
				}
			} else {
				// No lids open: Regular obnoxious alarm
				// buzzer_play_regular();
				k_msleep(400);
			}
		}

		if (alarm_cancelled) {
			printk("Alarm cancelled successfully.\n");
			schedule_pill_alarm(); // Schedule for next time slot
		} else {
			// Snooze or Timed out
			uint32_t snooze_s = alarm_repetition_period;
			if (snooze_s == 0) snooze_s = 300; // Default 5 mins if not set

			printk("Alarm snoozed/timed out. Rescheduling in %u seconds\n", snooze_s);

			int64_t next_s = (ble_time_get_unix_ms() / 1000) + snooze_s;
			alarm_set((uint32_t)next_s, pill_alarm_callback, (void *)current_active_config);
		}

		alarm_ringing = false;
	}
}

K_THREAD_DEFINE(buzzer_thread_id, BUZZER_STACK_SIZE,
                buzzer_thread_fn, NULL, NULL, NULL,
                BUZZER_PRIORITY, 0, 0);

void snooze_pill_alarm(void)
{
	if (alarm_ringing) {
		printk("Snoozing alarm...\n");
		snooze_requested = true;
	}
}

void cancel_pill_alarm(void)
{
	if (alarm_ringing) {
		alarm_cancelled = true;
	}
}

// Callbacks from other modules
void pill_alarm_button_pressed(void)
{
	if (!alarm_ringing) return;

	struct lid_status status;
	get_lid_status(&status);

	// "pressing the button when the lid is open" (implies correct lid)
	struct bt_cts_time_format current_time;
	ble_time_get_current(&current_time);
	uint8_t day = current_time.wday - 1;

	if (status.count == 1 && is_specific_lid_open(day, current_active_config->n_batch_of_day)) {
		cancel_pill_alarm();
	} else {
		// snooze if button pressed otherwise?
		// User: "The only way to get rid of the alarm is ... OR by pressing the button when the lid is open"
		// This implies other button presses might snooze or be ignored.
		// Let's make it snooze.
		// But breaking the loop is tricky without more flags.
	}
}

void pill_alarm_pouring_detected(void)
{
	if (!alarm_ringing) return;

	struct lid_status status;
	get_lid_status(&status);

	struct bt_cts_time_format current_time;
	ble_time_get_current(&current_time);
	uint8_t day = current_time.wday - 1;

	if (status.count == 1 && is_specific_lid_open(day, current_active_config->n_batch_of_day)) {
		cancel_pill_alarm();
	}
}

void pill_alarm_lid_changed(void)
{
	// Can be used to update buzzer behavior immediately if needed
}

struct pill_alarm_daytimes main_pill_alarms = {
	.morning = { .hours = 8, .minutes = 0 },
	.evening = { .hours = 20, .minutes = 0 },
};

uint32_t alarm_repetition_period = 0;
uint16_t pill_state = 0;
bool do_not_disturb = false;

void set_pill_state_bit(uint8_t day, uint8_t phase, bool taken)
{
	uint8_t bit = (day * 2) + phase;
	if (bit >= 16) return;

	if (taken) {
		pill_state |= (1 << bit);
	} else {
		pill_state &= ~(1 << bit);
	}

	printk("Pill state updated: bit %u set to %u (state: 0x%04x)\n", bit, taken, pill_state);

	ble_pill_state_notify();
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
	struct pill_alarm_config *next_config;

	if (now_s < morning_s) {
		next_alarm_s = morning_s;
		next_config = &morning_config;
	} else if (now_s < evening_s) {
		next_alarm_s = evening_s;
		next_config = &evening_config;
	} else {
		// Both passed today, schedule for tomorrow morning
		next_alarm_s = morning_s + 86400;
		next_config = &morning_config;
	}

	printk("Scheduling next %s pill alarm for timestamp %u (in %u seconds)\n",
		   (next_config->n_batch_of_day == MORNING_BATCH) ? "Morning" : "Evening",
		   next_alarm_s, next_alarm_s - now_s);

	alarm_cancel(pill_alarm_callback);
	alarm_set(next_alarm_s, pill_alarm_callback, (void *)next_config);
}
