#ifndef BUTTON_DRIVER_H_
#define BUTTON_DRIVER_H_

// LEGEND
// PB13 = BUTTON[0] = BUTTON_1 SWITCH DOWN test point 39
// PB14 = BUTTON[1] = BUTTON_2 SWITCH UP   test point 35

#include <stdbool.h>
#include <stdint.h>
#include "gpio_driver.h"        /**< GPIO driver interface to include pull_conf_t */

typedef enum {                  /**< Button states - FSM with  2 stable states */
    BUTTON_STATE_RELEASED = 0,  /**< Unpressed Button with 3v2 or 3v1 Pull Up */
    BUTTON_STATE_PRESSED        /**< Pressed Button with 0v0 Pull Down */
} button_state_t;

typedef enum {                  /**< Button identifiers */
    BUTTON_ON = 0,              /**< BUTTON_1 = 0, */
    BUTTON_OFF = 1,             /**< BUTTON_2 = 1  */
    BUTTON_COUNT                /**< Sentinel value */
} button_id_t;

/**
 * @brief Runtime configuration/status of a single button under test.
 *
 * id             -- button identifier (BUTTON_ON=1, BUTTON_OFF=2 in 1-based user view)
 * tracked_state  -- state currently being confirmed (PRESSED or RELEASED)
 * pressure_count -- number of debounced press events recorded so far
 */
typedef struct {
    uint8_t        id;              /**< 1-based button index (1 = BUTTON_ON, 2 = BUTTON_OFF) */
} button_config_t;

void           button_driver_init(void);
void           button_driver_update(void);              /**< Call every 100 ms: promotes stable state after two consecutive identical reads */
bool           button_driver_read_raw(button_id_t id); /**< Raw GPIO read, takes button_id_t enum */
button_state_t button_driver_get_state(button_id_t id);

#endif