#pragma once

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

int process_mpu(const struct device *dev);
void handle_mpu_drdy(const struct device *dev, const struct sensor_trigger *trig);
