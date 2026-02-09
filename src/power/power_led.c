#include "power_led.h"
#include <zephyr/kernel.h>
#include <dk_buttons_and_leds.h>
#include "../bluetooth/ble_conn.h"

#define PRIORITY 5
#define LED_ON_TIME_MS 200
#define POWER_LED DK_LED1

static uint16_t led_delay;


static void power_led_check_conn()
{
    if (ble_conn_is_connected()) {
        led_delay = 1000;
    } else {
        led_delay = 200;
    }
}

void power_led_thread(void)
{
    dk_leds_init();
    led_delay = 500;

    while (1) {
        power_led_check_conn();
        
        dk_set_led(POWER_LED, 1);
        k_msleep(LED_ON_TIME_MS);
        dk_set_led(POWER_LED, 0);
        k_msleep(led_delay);
    }
}


K_THREAD_DEFINE(power_led_thread_id, 1024, power_led_thread, NULL, NULL, NULL,
                PRIORITY, 0, 0);

int power_led_kill(void)
{
    int ret;
    ret = dk_set_led(POWER_LED, 0);
    if (ret) {
        return ret;
    }
    
    k_thread_abort(power_led_thread_id);
    return 0;
}