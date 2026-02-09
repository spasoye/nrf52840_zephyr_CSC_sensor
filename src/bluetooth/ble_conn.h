/* ble_conn.h - Bluetooth connection management */

/*
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stdbool.h>

#ifndef BLE_CONN_H_
#define BLE_CONN_H_

/**
 * @brief Initialize Bluetooth and start advertising
 *
 * Enables Bluetooth, starts advertising with CSC and BAS services.
 *
 * @return 0 on success, negative error code on failure
 */
int ble_conn_init(void);

bool ble_conn_is_connected(void);

#endif /* BLE_CONN_H_ */
