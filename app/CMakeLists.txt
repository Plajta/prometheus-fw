# PlajTime Efficient Firmware
# Copyright (c) 2026 Plajta corp. - Based on nRF Connect SDK example app
# Copyright (c) 2021 Nordic Semiconductor ASA
# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.13.1)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(app LANGUAGES C)

target_include_directories(app PRIVATE include)

target_sources(app PRIVATE src/main.c src/ble.c src/mpu.c src/lid.c src/but.c src/buzzer.c src/shell.c src/alarm.c src/indicator.c src/pill_alarm.c)
