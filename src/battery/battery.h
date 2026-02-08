#ifndef BATTERY_H_
#define BATTERY_H_

#include <zephyr/types.h>

/**
 * @brief Initialize the battery measurement subsystem
 * @return 0 on success, negative error code otherwise
 */
int battery_init(void);

/**
 * @brief Read the battery voltage in millivolts
 * @param voltage_mv Pointer to store voltage in millivolts
 * @return 0 on success, negative error code otherwise
 */
int battery_get_voltage_mv(int32_t *voltage_mv);

int battery_get_extr_voltage_mv(int32_t *voltage_mv);
/**
 * @brief Get battery level as percentage (0-100)
 *
 * Converts battery voltage to percentage based on LiPo discharge curve.
 * Uses approximation: 3000mV = 0%, 4200mV = 100%
 *
 * @return Battery level percentage (0-100)
 */
uint8_t battery_get_level_percent(void);

uint8_t battery_get_extr_level_percent(void);

#endif /* BATTERY_H_ */
