/* main.c - Application main entry point */

/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/bluetooth/services/bas.h>

#include "bluetooth/ble_conn.h"
#include "bluetooth/ble_csc.h"

static void bas_notify(void)
{
	uint8_t battery_level = bt_bas_get_battery_level();

	battery_level--;

	if (!battery_level) {
		battery_level = 100U;
	}

	bt_bas_set_battery_level(battery_level);
}

int main(void)
{
	int err;

	printk("Starting Cycling Speed and Cadence application\n");

	/* Initialize Bluetooth */
	err = ble_conn_init();
	if (err) {
		printk("Failed to initialize Bluetooth (err %d)\n", err);
		return 0;
	}

	/* Main loop */
	while (1) {
		k_sleep(K_SECONDS(1));

		/* CSC simulation */
		if (ble_csc_is_simulation_enabled()) {
			ble_csc_simulate();
		}

		/* Battery level simulation */
		bas_notify();
	}

	return 0;
}
