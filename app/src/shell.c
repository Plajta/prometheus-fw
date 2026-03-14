#include <time.h>
#include "protocol.h"
#include "shell.h"

extern const struct device *uart_dev;

// Test custom SHELL commands

static int cmd_gpu_set_time(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	struct timespec tp;

	sys_clock_gettime(SYS_CLOCK_REALTIME, &tp);

	send_packet_sync(uart_dev, 0x20, (const uint8_t *)&tp.tv_sec, sizeof(time_t));
	shell_print(sh, "Synced GPU with system time");

	return 0;
}

static int cmd_ping(const struct shell *sh, size_t argc, char **argv){
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "pong");

	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(plajtime_gpu_subcommands,
	SHELL_CMD(set_time, NULL, "Set GPU time", cmd_gpu_set_time),
	SHELL_SUBCMD_SET_END /* Array terminated. */
);

SHELL_STATIC_SUBCMD_SET_CREATE(plajtime_subcommands,
	SHELL_CMD(gpu, &plajtime_gpu_subcommands, "GPU commands", NULL),
	SHELL_CMD(ping, NULL, "Ping", cmd_ping),
	SHELL_SUBCMD_SET_END /* Array terminated. */
);
SHELL_CMD_REGISTER(plajtime, &plajtime_subcommands, "PlajTime commands", NULL);
