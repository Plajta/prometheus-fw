# Copyright (c) 2026 Plajta corp. - based on promicro_nrf52840
# Copyright (c) 2024 MASSDRIVER EI (massdriver.space)
# SPDX-License-Identifier: GPL-3.0-or-later

board_runner_args(jlink "--device=nRF52840_xxAA" "--speed=4000")
board_runner_args(pyocd "--target=nrf52840" "--frequency=50000")
board_runner_args(openocd --cmd-pre-load "adapter speed 50")
board_runner_args(openocd --cmd-reset-halt "reset halt")

set(OPENOCD_NRF5_INTERFACE "cmsis-dap")

include(${ZEPHYR_BASE}/boards/common/jlink.board.cmake)
include(${ZEPHYR_BASE}/boards/common/pyocd.board.cmake)
include(${ZEPHYR_BASE}/boards/common/openocd-nrf5.board.cmake)
