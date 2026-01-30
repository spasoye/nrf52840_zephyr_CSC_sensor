#ifndef REED_SWITCH_H_
#define REED_SWITCH_H_

#include <zephyr/types.h>

/* Debounce time in milliseconds (adjust based on your reed switch characteristics) */
#define REED_SWITCH_DEBOUNCE_MS 20

int reed_switch_init(void);
void reed_switch_get_event_count(int32_t *count);
void reed_switch_reset_event_count(void);

#endif /* REED_SWITCH_H_ */