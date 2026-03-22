# Prometheus FW
Made in NCS, it's kinda complicated TBH

# Troubleshooting
When flashing over SWD gets stuck, try powercycling, if that doesn't help this prolly will, but will also erase the whole flash
```shell
openocd -f interface/cmsis-dap.cfg -f target/nrf52.cfg -c "adapter speed 50" -c "init" -c "nrf52_recover" -c "shutdown"
```

# Licensing
This project is built on the principles of open-source hardware and software. We believe in the freedom to tinker, and we want to ensure that improvements to this smartwatch remain available to everyone.

The firmware in this repository is licensed under the GNU General Public License v3 (GPLv3). Thus any derivative work or modifications to this software must also be released under the GPLv3, ensuring the source code remains open for everyone.

Portions of this project are based on example code provided by Nordic Semiconductor ASA, originally licensed under Apache 2.0. In compliance with the Apache license, all original copyright notices have been preserved. As per GPLv3 compatibility, the combined work is distributed under the GPLv3.

Plajta corp. is an independent open-source development team and is not a legally registered corporation.

# Upcoming (monday)
- [x] Rework from PlajTime signature to Prometheus
- [x] Add code for MPU6050
- [x] Finish code for Hall-sensors
- [x] Beeper code (hell yeahhh babyyy)
- [ ] Fix neopixel
- [ ] Rework BLE connection
- [ ] Redo the alarms so they can be stopped (kinda???)
- [ ] Force sync with a phone (or be abnoxious about it) after some days because of time drift
- [x] Different buzzer tones :3 (Genuinely not possible with the hardware we have right now)
