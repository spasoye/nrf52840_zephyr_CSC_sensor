/* ble_csc.h - Bluetooth Cycling Speed and Cadence Service */

/*
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BLE_CSC_H_
#define BLE_CSC_H_

#include <zephyr/types.h>
#include <stdbool.h>

/**
 * @brief Initialize the CSC (Cycling Speed and Cadence) service
 *
 * Sets up the BLE GATT service for cycling speed and cadence measurements.
 */
void ble_csc_init(void);

/**
 * @brief Check if CSC simulation is enabled
 *
 * @return true if notifications are enabled and simulation should run
 */
bool ble_csc_is_simulation_enabled(void);

/**
 * @brief Run CSC simulation step
 *
 * Simulates wheel and crank revolutions and sends notifications.
 * Should be called periodically (e.g., once per second).
 */
void ble_csc_simulate(void);

#endif /* BLE_CSC_H_ */
