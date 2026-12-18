#ifndef LED_DRIVER_H_
#define LED_DRIVER_H_

// LEGEND (USER_INTERFACE_LED[])

// Enable  Class C1: THE colour multiplexer

// PB15 = [0] = LED_RGB_BLUE_EN
// PC6  = [1] = LED_RGB_GREEN_EN
// PC7  = [2] = LED_RGB_RED_EN

// Disable Class C2: the physical LED array to blink choosing colour.

// PA10 = [3] = LED_DIS_1
// PA9  = [4] = LED_DIS_2
// PA8  = [5] = LED_DIS_3
// PC9  = [6] = LED_DIS_4
// PC8  = [7] = LED_DIS_5  -- LD5  (schematic error, excluded)

#include <stdbool.h>
#include <stdint.h>
#include "gpio_driver.h"
#include "pwm_driver.h"


typedef enum {
    // ENABLE
    LED_RGB_BLUE_EN  = 0,
    LED_RGB_GREEN_EN = 1,
    LED_RGB_RED_EN   = 2,
    // DISABLE
    LED_DIS_1        = 3,
    LED_DIS_2        = 4,
    LED_DIS_3        = 5,   /* LED_DIS_5 = 7 -- LD5 does not exist (schematic error) */
    LED_DIS_4        = 6,
    
    LED_COUNT        = 7    /**< Sentinel — LD5 excluded */
} led_id_t;

/* PNP: gpio_reset 
   NPN: gpio_set */
//typedef enum{

//} led_color_t;

void led_driver_init(void);
void led_driver_set(led_id_t id, bool state);   /**< Immediate command, called by setter only */

void green_strip_active(bool active_trigger);
void blue_strip_active(bool active_trigger);
void red_strip_active(bool active_trigger);
void yellow_strip_active(bool active_trigger);
void white_strip_active(bool active_trigger);
void progressive_bar_up_active(bool active_trigger);
void progressive_bar_down_active(bool active_trigger);
void white_customized(void);
#endif