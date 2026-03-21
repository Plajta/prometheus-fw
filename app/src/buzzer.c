#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>

#include "include/buzzer.h"
#include "include/sound.h"

#define BUZZER_CH 0
#define BUZZER_FREQ 2000
#define BUZZER_SEQUENCE 5

#define NS_TO_HZ(_ns) (NSEC_PER_SEC / (_ns))

const struct device *pwm = DEVICE_DT_GET(DT_NODELABEL(pwm0));

static int beep() {
    if (!device_is_ready(pwm)) {
        return 1;
    }

    uint32_t period = PWM_HZ(BUZZER_FREQ);
    uint32_t pulse = period / 2;

    pwm_set(pwm, BUZZER_CH, period, pulse, PWM_POLARITY_NORMAL);
    k_msleep(500);

    pwm_set(pwm, BUZZER_CH, period, 0, PWM_POLARITY_NORMAL);
    k_msleep(500);

    return 0;
}

int run_buzz_sequence() {
    for (uint32_t i = 0; i < BUZZER_SEQUENCE; i++) {
        if (beep() != 0) {
            return 0; // TODO, solve that later i guess
        }
    }
    return 0;
}

int run_sound_sequence() {
    for (int i = 0; i < sound_wav_len; i++) {
        uint32_t period = PWM_HZ(16000);
        uint32_t pulse = (period * sound_wav[i]) / 255;

        pwm_set(pwm, BUZZER_CH, period, pulse, PWM_POLARITY_NORMAL);
        
        k_busy_wait(125); 
    }
    pwm_set(pwm, BUZZER_CH, PWM_HZ(1000), 0, PWM_POLARITY_NORMAL);
}
