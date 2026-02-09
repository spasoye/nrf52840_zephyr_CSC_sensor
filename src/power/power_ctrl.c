#include "power_ctrl.h"
#include "power_led.h"
#include <zephyr/input/input.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>

#include <zephyr/sys/poweroff.h>

#include <hal/nrf_gpio.h>
#include "../reed_switch/reed_switch.h"

#include <zephyr/bluetooth/bluetooth.h>

static const struct gpio_dt_spec pwr_btn =
	GPIO_DT_SPEC_GET(DT_NODELABEL(power_button), gpios);

static void power_event_cb(struct input_event *evt, void *user_data)
{
    if (evt->code == INPUT_KEY_POWER && evt->value == 1) {
        printk("New power button long press detected, powering off...\n");
        reed_switch_disable_interrupt();
        bt_disable();

        /* Wait for button release - can't enter System OFF with DETECT active */
        printk("Waiting for button release...\n");
        while (gpio_pin_get_dt(&pwr_btn)) {
            k_sleep(K_MSEC(50));
        }
        k_sleep(K_MSEC(100)); /* debounce */
        printk("Button released. Configuring wake source...\n");


        // TODO: Claude wrote this, have no idea what does this do but
        /* Clear any pending LATCH on pin 8 */
        NRF_P0->LATCH = BIT(8);

        /* Configure pin with SENSE in one HAL call */
        nrf_gpio_cfg_sense_input(NRF_GPIO_PIN_MAP(0, 8),
                                 NRF_GPIO_PIN_PULLUP,
                                 NRF_GPIO_PIN_SENSE_LOW);

        /* Debug: verify SENSE is set (bits 16-17: 3=SenseLow) */
        uint32_t cnf = NRF_P0->PIN_CNF[8];
        printk("PIN_CNF[8] = 0x%08x, SENSE field = %d (expect 3)\n",
               cnf, (cnf >> 16) & 3);

        power_led_kill();
        printk("Entering System OFF...\n");

        sys_poweroff();
    }
}

INPUT_CALLBACK_DEFINE(DEVICE_DT_GET(DT_NODELABEL(power_longpress)), power_event_cb, NULL);