/* ble_conn.c - Bluetooth connection management implementation */

/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "ble_conn.h"
#include "ble_csc.h"
#include "../power/power_ctrl.h"

#include <zephyr/types.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/bluetooth/services/bas.h>

/* Work item for deferred advertising restart */
static struct k_work adv_work;
static bool conn_flag = false;

/* Advertising data */
static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
    BT_DATA_BYTES(BT_DATA_UUID16_ALL,
              BT_UUID_16_ENCODE(BT_UUID_CSC_VAL),
              BT_UUID_16_ENCODE(BT_UUID_BAS_VAL))
};

/* Scan response data */
static const struct bt_data sd[] = {
    BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME,
        sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

/* Work handler for deferred advertising restart */
static void adv_work_handler(struct k_work *work)
{
    int err;

    err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad),
                  sd, ARRAY_SIZE(sd));
    if (err) {
        printk("Advertising failed to restart (err %d)\n", err);
        return;
    }

    printk("Advertising restarted\n");
}

/* Connection callbacks */
static void connected(struct bt_conn *conn, uint8_t err)
{
    if (err) {
        printk("Connection failed, err 0x%02x %s\n", err,
               bt_hci_err_to_str(err));
    } else {
        printk("Connected\n");
        conn_flag = true;
        power_sleep_timer_cancel();
    }
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    printk("Disconnected, reason 0x%02x %s\n", reason,
           bt_hci_err_to_str(reason));
    
    conn_flag = false;

    /* Defer advertising restart to allow BLE stack to release resources */
    k_work_submit(&adv_work);
    power_sleep_timer_start();
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
    .connected = connected,
    .disconnected = disconnected,
    // TODO: recycle callback
};

/* Bluetooth ready callback */
static void bt_ready(void)
{
    int err;

    printk("Bluetooth initialized\n");

    /* Start advertising */
    err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad),
                  sd, ARRAY_SIZE(sd));
    if (err) {
        printk("Advertising failed to start (err %d)\n", err);
        return;
    }

    printk("Advertising successfully started\n");
}

/* Public API */
int ble_conn_init(void)
{
    int err;

    /* Initialize work item for advertising restart */
    k_work_init(&adv_work, adv_work_handler);

    /* Enable Bluetooth */
    err = bt_enable(NULL);
    if (err) {
        printk("Bluetooth init failed (err %d)\n", err);
        return err;
    }

    /* Initialize CSC service */
    ble_csc_init();

    /* Start advertising */
    bt_ready();

    /* Start sleep timer in case we never connect */
    power_sleep_timer_start();

    return 0;
}

bool ble_conn_is_connected(void)
{
    return conn_flag;
}
