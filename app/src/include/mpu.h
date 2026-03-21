#pragma once

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

int process_mpu(const struct device *dev);
int set_mpu_trigger(struct sensor_trigger *mpu_trigger, const struct device *dev);
int get_pour_state(); 
void handle_mpu_drdy(const struct device *dev, const struct sensor_trigger *trig);
