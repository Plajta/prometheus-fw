#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>

#include "include/buzzer.h"
#include "include/sound.h"

// Some buzzer stuff
#define BUZZER_CH 0
#define BUZZER_FREQ 2000
#define BUZZER_SEQUENCE 5

#define QUARTER 4
#define NOTE_LEN 60000

// Song settings
#define TEMPO 100
#define WHOLE_NOTE ((NOTE_LEN * QUARTER) / TEMPO)
#define NS_TO_HZ(_ns) (NSEC_PER_SEC / (_ns))

const struct device *pwm = DEVICE_DT_GET(DT_NODELABEL(pwm0));

#define MELODY_NOTES(melody) (sizeof(melody) / sizeof(melody[0]) / 2)

// Some basic buzzer sounds
int slow_buzzer_sound[] = {
    NOTE_E5, 2, REST, 2, NOTE_E5, 2, REST, 2, NOTE_E5, 2, REST, 2
};
int slow_buzzer_sound_len = MELODY_NOTES(slow_buzzer_sound);

int mid_buzzer_sound[] = {
    NOTE_E5, 4, REST, 4, NOTE_E5, 4, REST, 4, NOTE_E5, 4, REST, 4
};
int mid_buzzer_sound_len = MELODY_NOTES(mid_buzzer_sound);

int fast_buzzer_sound[] = {
    NOTE_E5, 8, REST, 8, NOTE_E5, 8, REST, 8, NOTE_E5, 8, REST, 8
};
int fast_buzzer_sound_len = MELODY_NOTES(fast_buzzer_sound);

static int play_note(int note_duration, int note) {
    if (!device_is_ready(pwm)) {
        return 1;
    }

    uint32_t period = PWM_HZ(BUZZER_FREQ);
    uint32_t pulse = period / 2;

    pwm_set(pwm, BUZZER_CH, period, pulse, PWM_POLARITY_NORMAL);
    k_msleep(note_duration);

    pwm_set(pwm, BUZZER_CH, 0, 0, PWM_POLARITY_NORMAL);
    k_msleep(100);

    return 0;
}

int play_sound(int melody[], int notes) {
    for (int curr_note = 0; curr_note < notes * 2; curr_note += 2) {
        int divider = melody[curr_note + 1];
        int note_duration = (WHOLE_NOTE) / divider;

        play_note(note_duration, melody[curr_note]);
    }
}

/*
    My special super function playing HOI4 naval sound - does not work unfortunately :(.
*/

int run_sound_sequence() {
    for (int i = 0; i < sound_wav_len; i++) {
        uint32_t period = PWM_HZ(16000);
        uint32_t pulse = (period * sound_wav[i]) / 255;

        pwm_set(pwm, BUZZER_CH, period, pulse, PWM_POLARITY_NORMAL);
        
        k_busy_wait(125); 
    }
    pwm_set(pwm, BUZZER_CH, PWM_HZ(1000), 0, PWM_POLARITY_NORMAL);
}
