#include <time.h>

#include "include/shell.h"
#include "include/mpu.h"

extern const struct device *mpu6050;

// Test custom SHELL commands

static int cmd_mpu(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	process_mpu(mpu6050);

	return 0;
}

static int cmd_ping(const struct shell *sh, size_t argc, char **argv){
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "pong");

	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(prometheus_gpu_subcommands,
	SHELL_CMD(set_time, NULL, "Get MPU time", cmd_mpu),
	SHELL_SUBCMD_SET_END /* Array terminated. */
);

SHELL_STATIC_SUBCMD_SET_CREATE(prometheus_subcommands,
	SHELL_CMD(gpu, &prometheus_gpu_subcommands, "Pill commands", NULL),
	SHELL_CMD(ping, NULL, "Ping", cmd_ping),
	SHELL_SUBCMD_SET_END /* Array terminated. */
);
SHELL_CMD_REGISTER(prometheus, &prometheus_subcommands, "Prometheus commands", NULL);
