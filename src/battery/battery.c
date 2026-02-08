#include "battery.h"

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/fuel_gauge.h>
#include <zephyr/sys/printk.h>

/* Internal VDDHDIV5 ADC channel from devicetree */
static const struct adc_dt_spec intr_adc_channel = ADC_DT_SPEC_GET(DT_PATH(zephyr_user));

static int16_t adc_buffer;
static struct adc_sequence intr_sequence = {
	.buffer = &adc_buffer,
	.buffer_size = sizeof(adc_buffer),
};

/* Fuel gauge device for external voltage divider */
static const struct device *fg_dev = DEVICE_DT_GET(DT_NODELABEL(fuel_gauge));

/* VDDH divider factor (VDDHDIV5 = VDDH / 5) */
#define VDDH_DIVIDER 5

/* LiPo battery voltage thresholds in mV (for internal linear fallback) */
#define BATTERY_MIN_MV 3000
#define BATTERY_MAX_MV 4200

int battery_init(void)
{
	int ret;

	/* Setup internal VDDHDIV5 ADC */
	if (!adc_is_ready_dt(&intr_adc_channel)) {
		printk("Error: ADC device not ready\n");
		return -ENODEV;
	}

	ret = adc_channel_setup_dt(&intr_adc_channel);
	if (ret < 0) {
		printk("Error: Internal ADC channel setup failed (err %d)\n", ret);
		return ret;
	}

	ret = adc_sequence_init_dt(&intr_adc_channel, &intr_sequence);
	if (ret < 0) {
		printk("Error: ADC sequence init failed (err %d)\n", ret);
		return ret;
	}

	/* Check fuel gauge device */
	if (!device_is_ready(fg_dev)) {
		printk("Warning: Fuel gauge device not ready\n");
	}

	printk("Battery module initialized successfully\n");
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

	*voltage_mv = val_mv * VDDH_DIVIDER;
	return 0;
}

int battery_get_extr_voltage_mv(int32_t *voltage_mv)
{
	fuel_gauge_prop_t prop = FUEL_GAUGE_VOLTAGE;
	union fuel_gauge_prop_val val;
	int ret;

	ret = fuel_gauge_get_props(fg_dev, &prop, &val, 1);
	if (ret < 0) {
		printk("Error: Fuel gauge voltage read failed (err %d)\n", ret);
		return ret;
	}

	/* fuel gauge returns microvolts, convert to millivolts */
	*voltage_mv = val.voltage / 1000;
	return 0;
}

uint8_t battery_get_extr_level_percent(void)
{
	fuel_gauge_prop_t prop = FUEL_GAUGE_RELATIVE_STATE_OF_CHARGE;
	union fuel_gauge_prop_val val;
	int32_t voltage_mv;
	int ret;

	/* Print voltage for debugging */
	ret = battery_get_extr_voltage_mv(&voltage_mv);
	if (ret == 0) {
		printk("External battery voltage: %d mV\n", voltage_mv);
	}

	ret = fuel_gauge_get_props(fg_dev, &prop, &val, 1);
	if (ret < 0) {
		printk("External battery read failed, returning 0%%\n");
		return 0;
	}

	return (uint8_t)val.relative_state_of_charge;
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

	if (voltage_mv <= BATTERY_MIN_MV) {
		return 0;
	}
	if (voltage_mv >= BATTERY_MAX_MV) {
		return 100;
	}

	level = (uint8_t)(((voltage_mv - BATTERY_MIN_MV) * 100) /
			  (BATTERY_MAX_MV - BATTERY_MIN_MV));

	return level;
}
