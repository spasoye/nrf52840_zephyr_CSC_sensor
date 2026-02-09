# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

# Set devicetree overlay file
set(DTC_OVERLAY_FILE ${CMAKE_CURRENT_SOURCE_DIR}/boards/promicro_nrf52840.overlay)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(nrf52840_zephyr_CSC)

target_sources(app PRIVATE
	src/main.c
	src/bluetooth/ble_conn.c
	src/bluetooth/ble_csc.c
	src/reed_switch/reed_switch.c
	src/battery/battery.c
	src/power/power_ctrl.c
	src/power/power_led.c
)
