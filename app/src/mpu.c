#include <zephyr/kernel.h>

#include "include/mpu.h"

// This MPU6050 code is made trigger-based, so INT pin is required for setup :)

int process_mpu(const struct device *dev) {
    struct sensor_value accel[3];
    struct sensor_value gyro[3];

    int rc = sensor_sample_fetch(dev);
    
    if (rc == 0) rc = sensor_channel_get(
        dev,
        SENSOR_CHAN_ACCEL_XYZ,
        accel
    );
    if (rc == 0) rc = sensor_channel_get(
        dev,
        SENSOR_CHAN_GYRO_XYZ,
        gyro
    );

    // TODO: Add custom processing
    if (rc == 0) {
        double accel_x = sensor_value_to_double(&accel[0]);
        double accel_y = sensor_value_to_double(&accel[1]);
        double accel_z = sensor_value_to_double(&accel[2]);

        double gyro_x = sensor_value_to_double(&gyro[0]);
        double gyro_y = sensor_value_to_double(&gyro[1]);
        double gyro_z = sensor_value_to_double(&gyro[2]);

        printk("----\n");
        printk("accel: %f, %f, %f\n", accel_x, accel_y, accel_z);
        printk("gyro: %f, %f, %f\n", gyro_x, gyro_y, gyro_z);
        printk("----\n");
    } else {
        printk("sample fetch/get failed: %d\n", rc);
    }

    return rc;
}

void handle_mpu_drdy(
    const struct device *dev,
    const struct sensor_trigger *trig
) {
    int rc = process_mpu(dev);

    if (rc != 0) {
        printf("Cancelling trigger due to failure: %d\n", rc);
        (void) sensor_trigger_set(dev, trig, NULL);
        return;
    }
}
