#ifndef REED_SWITCH_H_
#define REED_SWITCH_H_

#include <zephyr/types.h>

/* Debounce time in milliseconds (adjust based on your reed switch characteristics) */
#define REED_SWITCH_DEBOUNCE_MS 20

/**
 * @brief Reed switch event data for CSC integration
 *
 * Contains all data needed for Bluetooth CSC measurements
 */
struct reed_switch_event_data {
    uint32_t count;           /* Cumulative revolution count */
    uint16_t last_event_time; /* Last event time in 1/1024 sec units (CSC format) */
    bool has_new_event;       /* True if new event since last read */
};

int reed_switch_init(void);
void reed_switch_get_event_count(int32_t *count);
void reed_switch_reset_event_count(void);

#endif /* REED_SWITCH_H_ */