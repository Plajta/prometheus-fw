#include <time.h>

#include "include/shell.h"

extern const struct device *uart_dev;

// Test custom SHELL commands

static int cmd_gpu_set_time(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	struct timespec tp;

	sys_clock_gettime(SYS_CLOCK_REALTIME, &tp);
	shell_print(sh, "Synced GPU with system time");

	return 0;
}

static int cmd_ping(const struct shell *sh, size_t argc, char **argv){
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "pong");

	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(prometheus_gpu_subcommands,
	SHELL_CMD(set_time, NULL, "Set GPU time", cmd_gpu_set_time),
	SHELL_SUBCMD_SET_END /* Array terminated. */
);

SHELL_STATIC_SUBCMD_SET_CREATE(prometheus_subcommands,
	SHELL_CMD(gpu, &prometheus_gpu_subcommands, "Pill commands", NULL),
	SHELL_CMD(ping, NULL, "Ping", cmd_ping),
	SHELL_SUBCMD_SET_END /* Array terminated. */
);
SHELL_CMD_REGISTER(prometheus, &prometheus_subcommands, "Prometheus commands", NULL);
