#include <math.h>
#include <zephyr/kernel.h>

#include "include/mpu.h"
#include "include/pill_alarm.h"
#include "zephyr/drivers/sensor.h"

#define GYRO_MOTION_THRESHOLD 1.5
#define ACCEL_INVERTED_LIMIT -8.0
#define ACCEL_UPRIGHT_LIMIT 8.0

// Switch
typedef enum {
    BOX_IDLE,
    BOX_POURING
} box_state;

static volatile box_state current_box_state = BOX_IDLE;
static struct sensor_value last_gyro[3] = { 0 };
static bool first_sample = true;

int get_pour_state() {
    // 0 for IDLE state
    // 1 for POURING state
    return current_box_state;
}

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

    double accel_z = sensor_value_to_double(&accel[2]);

    double gyro_total_delta = 0.0;
    if (!first_sample) {
        double dgx = fabs(sensor_value_to_double(&gyro[0]) - sensor_value_to_double(&last_gyro[0]));
        double dgy = fabs(sensor_value_to_double(&gyro[1]) - sensor_value_to_double(&last_gyro[1]));
        double dgz = fabs(sensor_value_to_double(&gyro[2]) - sensor_value_to_double(&last_gyro[2]));

        gyro_total_delta = dgx + dgy + dgz;
    }

    // Switch
    if (current_box_state == BOX_IDLE) {
        // Check if gyro change
        if (gyro_total_delta > GYRO_MOTION_THRESHOLD && accel_z < ACCEL_INVERTED_LIMIT) {
            current_box_state = BOX_POURING; // Retype state
            printk("State: Pouring...\n");
            pill_alarm_pouring_detected();
        }
    } else if (current_box_state == BOX_POURING) {
        if (accel_z > ACCEL_UPRIGHT_LIMIT) {
            current_box_state = BOX_IDLE; // Retype state
            printk("State: Finished pouring\n");
        }
    }
    
    for (int i = 0; i < 3; i++) {
        last_gyro[i] = gyro[i];
    }
    first_sample = false;

    return rc;
}

int set_mpu_trigger(
    struct sensor_trigger *mpu_trigger,
    const struct device *dev
) {
    *mpu_trigger = (struct sensor_trigger) {
		.type = SENSOR_TRIG_DATA_READY,
		.chan = SENSOR_CHAN_ALL
	};

    if (sensor_trigger_set(dev, mpu_trigger, handle_mpu_drdy) < 0) {
        return 1;
    }
    printk("Configured for triggered sampling\n");
    return 0;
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
