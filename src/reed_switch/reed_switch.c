#include "reed_switch.h"

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/atomic_types.h>
#include <zephyr/sys/atomic.h>


/*
    * Define the devicetree node for the reed switch
 */

#define REED_SWITCH_NODE DT_ALIAS(reed_switch)
#if !DT_NODE_HAS_STATUS(REED_SWITCH_NODE, okay)
#error "Unsupported board: reed_switch devicetree alias is not defined"
#endif

static struct gpio_dt_spec reed_switch_gpio = GPIO_DT_SPEC_GET_OR(REED_SWITCH_NODE, gpios, {0});
static struct gpio_callback reed_switch_cb;

static atomic_t reed_switch_event_count = ATOMIC_INIT(0);

static void reed_switch_callback_handler(const struct device *port,
                                         struct gpio_callback *cb,
                                         gpio_port_pins_t pins)
{
    printk("Reed switch activated!\n");
    atomic_inc(&reed_switch_event_count);
}

int reed_switch_init(void)
{
    int ret;

    if (!device_is_ready(reed_switch_gpio.port)) {
        printk("Error: Reed switch GPIO device not ready\n");
        return 0;
    }

    ret = gpio_pin_configure_dt(&reed_switch_gpio, GPIO_INPUT);
    if (ret != 0) {
        printk("Error %d: failed to configure %s pin %d pin\n", ret,
               reed_switch_gpio.port->name, reed_switch_gpio.pin);
        return ret;
    }

    ret = gpio_pin_interrupt_configure_dt(&reed_switch_gpio,
                                         GPIO_INT_EDGE_TO_ACTIVE);
    if (ret != 0) {
        printk("Error %d: failed to configure interrupt on %s pin %d\n", ret,
               reed_switch_gpio.port->name, reed_switch_gpio.pin);
        return ret;
    }
    
    gpio_init_callback( &reed_switch_cb, reed_switch_callback_handler,
                      BIT(reed_switch_gpio.pin));
    gpio_add_callback(reed_switch_gpio.port, &reed_switch_cb);
    printk("Reed switch initialized on %s pin %d\n",
           reed_switch_gpio.port->name, reed_switch_gpio.pin);

    return 0;
}

void reed_switch_get_event_count(int32_t *count)
{
    *count = atomic_get(&reed_switch_event_count);
}