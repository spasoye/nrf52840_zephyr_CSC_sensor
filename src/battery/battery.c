#include "battery.h"

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/sys/printk.h>

/* ADC channel from devicetree */
static const struct adc_dt_spec extr_adc_channel = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 1);

static const struct adc_dt_spec intr_adc_channel = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 0);

/* ADC sequence configuration */
static int16_t adc_buffer;
static struct adc_sequence intr_sequence = {
    .buffer = &adc_buffer,
    .buffer_size = sizeof(adc_buffer),
};

static struct adc_sequence extr_sequence = {
    .buffer = &adc_buffer,
    .buffer_size = sizeof(adc_buffer),
};


/* LiPo battery voltage thresholds in mV */
#define BATTERY_MIN_MV 3000  /* Empty (0%) */
#define BATTERY_MAX_MV 4200  /* Full (100%) */

/* VDDH divider factor (VDDHDIV5 = VDDH / 5) */
#define VDDH_DIVIDER 5


#define EXT_DIVIDER_NUM   200   /* (R1 + R2) = 3M */
#define EXT_DIVIDER_DENOM 100   /* R2 = 2M */

int battery_init(void)
{
    int ret = -ENOENT;

    /* Check if ADC device is ready */
    if (!adc_is_ready_dt(&intr_adc_channel)) {
        printk("Error: ADC device not ready\n");
        return -ENODEV;
    }

    /* Check if external ADC device is ready*/
    if (!adc_is_ready_dt(&extr_adc_channel)) {
        printk("Warning: External ADC device not ready, battery measurement may be inaccurate\n");
    }

    /* Setup ADC channel */
    ret = adc_channel_setup_dt(&intr_adc_channel);
    if (ret < 0) {
        printk("Error: Internal ADC channel setup failed (err %d)\n", ret);
        return ret;
    }

    /* Setup external ADC channel (if available) */
    ret = adc_channel_setup_dt(&extr_adc_channel);
    if (ret < 0) {
        printk("Error: ADC channel setup failed (err %d)\n", ret);
        return ret;
    }

    /* Initialize ADC sequence */
    ret = adc_sequence_init_dt(&intr_adc_channel, &intr_sequence);
    if (ret < 0) {
        printk("Error: ADC sequence init failed (err %d)\n", ret);
        return ret;
    }

    ret = adc_sequence_init_dt(&extr_adc_channel, &extr_sequence);
    if (ret < 0) {
        printk("Error: External ADC sequence init failed (err %d)\n", ret);
        return ret;
    }

    printk("Battery ADC initialized successfully\n");
    return 0;
}

int battery_get_voltage_mv(int32_t *voltage_mv)
{
    int ret;
    int32_t val_mv;

    ret = adc_read_dt(&intr_adc_channel, &intr_sequence);
    if (ret < 0) {
        printk("Error: ADC read failed (err %d)\n", ret);
        return ret;
    }

    val_mv = adc_buffer;
    ret = adc_raw_to_millivolts_dt(&intr_adc_channel, &val_mv);
    if (ret < 0) {
        printk("Error: ADC conversion failed (err %d)\n", ret);
        return ret;
    }

    /* Multiply by divider since we're measuring VDDH/5 */
    *voltage_mv = val_mv * VDDH_DIVIDER;
    return 0;
}

int battery_get_extr_voltage_mv(int32_t *voltage_mv)
{
    int ret;
    int32_t val_mv;

    ret = adc_read_dt(&extr_adc_channel, &extr_sequence);
    if (ret < 0) {
        printk("Error: ADC read failed (err %d)\n", ret);
        return ret;
    }

    val_mv = adc_buffer;
    ret = adc_raw_to_millivolts_dt(&extr_adc_channel, &val_mv);
    if (ret < 0) {
        printk("Error: ADC conversion failed (err %d)\n", ret);
        return ret;
    }

    /* Multiply by divider since we're measuring VDDH/5 */
    *voltage_mv = (val_mv * EXT_DIVIDER_NUM )/ EXT_DIVIDER_DENOM;
    return 0;
}

uint8_t battery_get_extr_level_percent(void)
{
    int32_t voltage_mv;
    int ret;
    uint8_t level;

    ret = battery_get_extr_voltage_mv(&voltage_mv);
    if (ret < 0) {
        printk("External battery read failed, returning 0%%\n");
        return 0;
    }

    printk("External battery voltage: %d mV\n", voltage_mv);

    /* Clamp voltage to valid range */
    if (voltage_mv <= BATTERY_MIN_MV) {
        return 0;
    }
    if (voltage_mv >= BATTERY_MAX_MV) {
        return 100;
    }

    /* Linear interpolation between min and max */
    level = (uint8_t)(((voltage_mv - BATTERY_MIN_MV) * 100) /
              (BATTERY_MAX_MV - BATTERY_MIN_MV));

    return level;
}

uint8_t battery_get_level_percent(void)
{
    int32_t voltage_mv;
    int ret;
    uint8_t level;

    ret = battery_get_voltage_mv(&voltage_mv);
    if (ret < 0) {
        printk("Internal battery read failed, returning 0%%\n");
        return 0;
    }

    printk("Internal battery voltage: %d mV\n", voltage_mv);

    /* Clamp voltage to valid range */
    if (voltage_mv <= BATTERY_MIN_MV) {
        return 0;
    }
    if (voltage_mv >= BATTERY_MAX_MV) {
        return 100;
    }

    /* Linear interpolation between min and max */
    level = (uint8_t)(((voltage_mv - BATTERY_MIN_MV) * 100) /
              (BATTERY_MAX_MV - BATTERY_MIN_MV));

    return level;
}
