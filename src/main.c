/* main.c - Application main entry point */

/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/bluetooth/services/bas.h>

#include "bluetooth/ble_conn.h"
#include "bluetooth/ble_csc.h"

#include "reed_switch/reed_switch.h"

#include "battery/battery.h"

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
	struct reed_switch_event_data wheel_data;
	int32_t voltage_mv;

	err = battery_init();
	if (err) {
		printk("Battery init failed (err %d)\n", err);
	}
    else {
        printk("Battery module initialized\n");
    }

	printk("Starting Cycling Speed and Cadence application\n");

	/* Initialize Bluetooth */
	err = ble_conn_init();
	if (err) {
		printk("Failed to initialize Bluetooth (err %d)\n", err);
		return 0;
	}

	/* Initialize reed switch */
	err = reed_switch_init();
	if (err) {
		printk("Failed to initialize reed switch (err %d)\n", err);
		return 0;
	}

	printk("CSC sensor ready - reed switch events will be sent as wheel revolutions\n");

	/* Main loop */
	while (1) {
		k_sleep(K_SECONDS(1));

		/* Get real wheel revolution data from reed switch */
		reed_switch_get_csc_data(&wheel_data);

		/* Send CSC measurement if BLE client is connected and subscribed */
		if (ble_csc_is_notify_enabled()) {
			ble_csc_update_wheel(wheel_data.count,
					     wheel_data.last_event_time,
					     wheel_data.has_new_event);

			if (wheel_data.has_new_event) {
				printk("CSC notify: wheel_revs=%u, event_time=%u\n",
				       wheel_data.count, wheel_data.last_event_time);
			}
		}

		/* Battery level simulation */
		battery_get_voltage_mv(&voltage_mv);
		printk("Battery voltage: %d mV\n", voltage_mv);
	}

	return 0;
}
