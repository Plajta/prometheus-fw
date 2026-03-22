#include <time.h>
#include <stdlib.h>
#include <zephyr/shell/shell.h>
#include <zephyr/kernel.h>
#include "include/shell.h"
#include "include/buzzer.h"
#include "include/alarm.h"
#include "include/ble.h"
#include "include/lid.h"
#include "zephyr/sys/printk.h"

extern const struct device *mpu6050;

// Test custom SHELL commands
static void alarm_callback(void *user_data)
{
	uint32_t ts = (uint32_t)(uintptr_t)user_data;
	printk("\n*** ALARM TRIGGERED for timestamp %u ***\n", ts);
}

static int cmd_alarm_set_time(const struct shell *sh, size_t argc, char **argv)
{
	if (argc < 2) {
		shell_error(sh, "Usage: set_alarm <timestamp>");
		return -EINVAL;
	}

	uint32_t ts = strtoul(argv[1], NULL, 10);
	int err = alarm_set(ts, alarm_callback, (void *)(uintptr_t)ts);

	if (err) {
		shell_error(sh, "Failed to set alarm: %d", err);
	} else {
		shell_print(sh, "Alarm set for %u", ts);
	}

	return 0;
}

static int cmd_time_get(const struct shell *sh, size_t argc, char **argv)
{
	int64_t now_ms = ble_time_get_unix_ms();
	shell_print(sh, "Current Unix time: %lld ms (%lld s)", now_ms, now_ms / 1000);
	return 0;
}

static int cmd_ping(const struct shell *sh, size_t argc, char **argv){
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "pong");

	return 0;
}

static int cmd_beep_slow(const struct shell *sh, size_t argc, char **argv) {
	printk("Playing slow beep sound\n");
	play_sound(slow_buzzer_sound, slow_buzzer_sound_len);
	return 0;
}

static int cmd_beep_mid(const struct shell *sh, size_t argc, char **argv) {
	printk("Play mid beep sound\n");
	play_sound(mid_buzzer_sound, mid_buzzer_sound_len);
	return 0;
}

static int cmd_hall_status(const struct shell *sh, size_t argc, char **argv)
{
	struct lid_status status;
	get_lid_status(&status);

	shell_print(sh, "Lid Status: %u open", status.count);
	
	// Check each of the 4 compartments
	for (uint8_t day = 0; day < 7; day++) {
		for (uint8_t phase = 0; phase < 2; phase++) {
			if (is_specific_lid_open(day, phase)) {
				shell_print(sh, " - Day %u, Phase %u: OPEN", day, phase);
			}
		}
	}
	
	if (status.count == 0) {
		shell_print(sh, " All lids are closed.");
	}

	return 0;
}

static int cmd_beep_fast(const struct shell *sh, size_t argc, char **argv) {
	printk("Play fast beep sound\n");
	play_sound(fast_buzzer_sound, fast_buzzer_sound_len);
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(prometheus_pill_subcommands,
	SHELL_CMD(set_alarm, NULL, "Set alarm <timestamp>", cmd_alarm_set_time),
	SHELL_CMD(get_time, NULL, "Get current time", cmd_time_get),
	SHELL_CMD(hall_status, NULL, "Read hall sensor states", cmd_hall_status),
	SHELL_CMD(play_slow_beep, NULL, "Play slow beeper", cmd_beep_slow),
	SHELL_CMD(play_mid_beep, NULL, "Play mid beeper", cmd_beep_mid),
	SHELL_CMD(play_fast_beep, NULL, "Play fast beeper", cmd_beep_fast),
	SHELL_SUBCMD_SET_END /* Array terminated. */
);

SHELL_STATIC_SUBCMD_SET_CREATE(prometheus_subcommands,
	SHELL_CMD(pill, &prometheus_pill_subcommands, "Pill commands", NULL),
	SHELL_CMD(ping, NULL, "Ping", cmd_ping),
	SHELL_SUBCMD_SET_END /* Array terminated. */
);
SHELL_CMD_REGISTER(prometheus, &prometheus_subcommands, "Prometheus commands", NULL);
