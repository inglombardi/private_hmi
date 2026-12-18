#include "led_driver.h"
#include "product_pin_config.h"
#include "product_hw_conf.h"

void led_driver_init(void)
{   
    // -----------------------------------------------------------------------
    // GPIO initialization for all LED pins (C1 enable)
    // -----------------------------------------------------------------------

    /* Class C1 — Enable lines (active HIGH): LOW = LED OFF at startup */

    const gpio_pin_config_t enable_led_cfg = {
        .init_state  = false,
        .type        = GPIO_PERIPHERAL, // for PWM this field "GPIO_Output" commuts to GPIO_PERIPHERAL
        .pull        = NO_PULL,
        .output_conf = PUSH_PULL,
    };
    /* C1: LED_RGB_BLUE_EN, LED_RGB_GREEN_EN, LED_RGB_RED_EN (indices 0-2) */

    for (uint8_t i = 0u; i < (uint8_t)LED_DIS_1; i++) {
        gpio_init(&USER_INTERFACE_LED[i], &enable_led_cfg);
    }

    // -----------------------------------------------------------------------
    // GPIO initialization for all LED pins (C2 disable)
    // -----------------------------------------------------------------------

    /* Class C2 — Disable lines (active LOW): HIGH = LED OFF at startup */
    
    const gpio_pin_config_t disable_led_cfg = {
        .init_state  = !(true),
        .type        = GPIO_PERIPHERAL, // for PWM this field "GPIO_Output" commuts to GPIO_PERIPHERAL
        .pull        = NO_PULL,
        .output_conf = PUSH_PULL,
    };

    /* C2: LED_DIS_1 .. LED_DIS_4 (indices 3-6) */

    for (uint8_t i = (uint8_t)LED_DIS_1; i < (uint8_t)LED_COUNT; i++) {
        gpio_init(&USER_INTERFACE_LED[i], &disable_led_cfg);
    }

    /* PWM timer init — Fixed Period to 1/ (1 kHz) for all channel LEDs.
     * The field duty_cycle of pwm_config_t is not used by pwm_driver_init;
     * each strip function sets the duty via pwm_timer_update_duty_cycle. */

    pwm_config_t pwm_cfg = { .period_us = 1000u, .duty_cycle = 0u };
    pwm_driver_init(PWM_TIMER_INSTANCE_3,  &pwm_cfg);
    pwm_driver_init(PWM_TIMER_INSTANCE_1,  &pwm_cfg);
    pwm_driver_init(PWM_TIMER_INSTANCE_12, &pwm_cfg); /* blue: TIM12_CH2, PB15 AF2 */
    
    /* Safe starting point: all LEDs OFF.
     * C1 enables at 0 % (active HIGH: 0 % = pin LOW = LED OFF).
     * C2 disables at 100 % (active LOW: 100 % = pin HIGH = LED OFF). */

    /* C1 — enables OFF */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1,  0u); /* green */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2,  0u); /* red   */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2,  0u); /* blue  */

    /* C2 — disables OFF */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3, 100u); /* DIS1 PA10 */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2, 100u); /* DIS2 PA9  */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1, 100u); /* DIS3 PA8  */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4, 100u); /* DIS4 PC9  */

    /* Start all channels — from this point pwm_timer_update_duty_cycle
     * governs the output directly on the running timer. */
    pwm_driver_start(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1); /* green     */
    pwm_driver_start(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2); /* red       */
    pwm_driver_start(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2); /* blue      */
    pwm_driver_start(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_4); /* DIS4 PC9  */
    pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1); /* DIS3 PA8  */
    pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2); /* DIS2 PA9  */
    pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3); /* DIS1 PA10 */
    

}


/* -----------------------------------------------------------------------
 * Static channel mapping (safety — do not modify):
 *
 * C1 Enable (active HIGH: 100 % = LED ON, 0 % = LED OFF)
 *   TIM3_CH1 — green (PC6, AF2)
 *   TIM3_CH2 — red   (PC7, AF2)
 *   TIM12_CH2 — blue (PB15, AF2)
 *
 * C2 Disable (active LOW: 0 % = LED ON, 100 % = LED OFF)
 *   TIM1_CH1 — DIS3 PA8     TIM1_CH2 — DIS2 PA9
 *   TIM1_CH3 — DIS1 PA10    TIM3_CH4 — DIS4 PC9
 * ----------------------------------------------------------------------- */

void green_strip_active(bool active_trigger)
{
    if (active_trigger)
    {
        /* Step 1: C1 — colour: green only */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2,   0u); /* blue  OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1, 100u); /* green ON  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2,   0u); /* red   OFF */

        /* Step 2: C2 — all DIS ON (0 % = pin LOW = LED enabled) */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3,   0u); /* DIS1 PA10 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2,   0u); /* DIS2 PA9  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1,   0u); /* DIS3 PA8  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4,   0u); /* DIS4 PC9  */

        /* Step 3: build final output */
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_3); /* blue      */
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2); /* green     */
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1); /* red       */
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1); /* DIS3 PA8  */
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2); /* DIS2 PA9  */
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3); /* DIS1 PA10 */
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4); /* DIS4 PC9  */
    }
    else {
        /* C1 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2,   0u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1,   0u);
        /* C2 OFF (100 % = pin HIGH = LED disabled) */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3, 100u); /* DIS1 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2, 100u); /* DIS2 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1, 100u); /* DIS3 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4, 100u); /* DIS4 OFF */
    }
}


void red_strip_active(bool active_trigger)
{
    if (active_trigger)
    {
        /* Step 1: C1 — colour: red only */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2,   0u); /* blue  OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1,   0u); /* green OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2, 100u); /* red   ON  */

        /* Step 2: C2 — all DIS ON */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3,   0u); /* DIS1 PA10 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2,   0u); /* DIS2 PA9  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1,   0u); /* DIS3 PA8  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4,   0u); /* DIS4 PC9  */

        /* Step 3: build final output */
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2);
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3);
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4);
    }
    else {
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2,   0u); /* blue  OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2,   0u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1,   0u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4, 100u);
    }
}


void yellow_strip_active(bool active_trigger)
{
    /* C1 duty values from commit 27bec7c0 (static / safety):
     *   TIM3_CH2 = 70 %   TIM3_CH1 = 5 %   (no Blue)
     */
    if (active_trigger)
    {
        /* Step 1: C1 — colour: yellow (R+G mix, Blue off) */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2,   0u); /* blue  OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2,  70u); /* green 70 % */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1,   5u); /* red    5 % */

        /* Step 2: C2 — all DIS ON */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3,   0u); /* DIS1 PA10 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2,   0u); /* DIS2 PA9  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1,   0u); /* DIS3 PA8  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4,   0u); /* DIS4 PC9  */

        /* Step 3: build final output */
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2);
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3);
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4);
    }
    else {
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2,   0u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1,   0u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4, 100u);
    }
}


void white_strip_active(bool active_trigger)
{
    /* White: R=100 %, G=100 %, B=100 %.
     * Tutti i canali RGB su TIM3 (CH1=red, CH2=green, CH3=blue).
     * DIS su TIM1_CH1-3 e TIM3_CH4 — nessuna sovrapposizione.
     */
    if (active_trigger)
    {
        /* C1 — colour: white */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2, 100u); /* blue  100 % */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2, 100u); /* green 100 % */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1, 100u); /* red   100 % */

        /* C2 — all DIS ON (0 % = LOW = segment enabled) */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3,   0u); /* DIS1 PA10 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2,   0u); /* DIS2 PA9  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1,   0u); /* DIS3 PA8  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4,   0u); /* DIS4 PC9  */

        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_3); /* blue      */
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2); /* green     */
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1); /* red       */
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1); /* DIS3 PA8  */
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2); /* DIS2 PA9  */
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3); /* DIS1 PA10 */
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4); /* DIS4 PC9  */
    }
    else
    {
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2,   0u); /* blue  OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2,   0u); /* green OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1,   0u); /* red   OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1,  PWM_TIM_CHANNEL_3, 100u); /* DIS1 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1,  PWM_TIM_CHANNEL_2, 100u); /* DIS2 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1,  PWM_TIM_CHANNEL_1, 100u); /* DIS3 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_4, 100u); /* DIS4 OFF */
    }
}


void progressive_bar_up_active(bool active_trigger)
{
    /* Ascending animation — active_trigger=true sets step 1 and starts all
     * channels. Steps 2-4 are applied by the caller (led_test_run) via direct
     * pwm_timer_update_duty_cycle calls with interleaved task_delay.
     *
     * C2 step table (active LOW: 0 %=ON, 100 %=OFF) — ASCENDING:
     *   Step 1 : DIS1=  0%, DIS2=100%, DIS3=100%, DIS4=100%
     *   Step 2 : DIS1= 60%, DIS2=  0%, DIS3=100%, DIS4=100%
     *   Step 3 : DIS1= 80%, DIS2= 60%, DIS3=  0%, DIS4=100%
     *   Step 4 : DIS1= 95%, DIS2= 80%, DIS3= 60%, DIS4=  0%
     */
    if (active_trigger)
    {
        /* C1 — static bar colour (from c42f0001 template) */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2,  20u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1,   0u);

        /* C2 — step 1: DIS1 ON, DIS2-4 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3,   0u); /* DIS1 PA10 ON  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2, 100u); /* DIS2 PA9  OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1, 100u); /* DIS3 PA8  OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4, 100u); /* DIS4 PC9  OFF */

        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2);
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3);
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4);
    }
    else
    {
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2,   0u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1,   0u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4, 100u);
    }
}


void progressive_bar_down_active(bool active_trigger)
{
    /* Descending animation — active_trigger=true sets step 1 and starts all
     * channels. Steps 2-4 are applied by the caller via direct
     * pwm_timer_update_duty_cycle calls with interleaved task_delay.
     *
     * C2 step table (active LOW: 0 %=ON, 100 %=OFF) — DESCENDING:
     *   Step 1 : DIS1=100%, DIS2=100%, DIS3=100%, DIS4=  0%
     *   Step 2 : DIS1=100%, DIS2=100%, DIS3=  0%, DIS4= 60%
     *   Step 3 : DIS1=100%, DIS2=  0%, DIS3= 60%, DIS4= 80%
     *   Step 4 : DIS1=  0%, DIS2= 60%, DIS3= 80%, DIS4= 95%
     */
    if (active_trigger)
    {
        /* C1 — static bar colour */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2,  20u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1,   0u);

        /* C2 — step 1: DIS4 ON, DIS1-3 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3, 100u); /* DIS1 PA10 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2, 100u); /* DIS2 PA9  OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1, 100u); /* DIS3 PA8  OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4,   0u); /* DIS4 PC9  ON  */

        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2);
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2);
        // pwm_driver_start(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3);
        // pwm_driver_start(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4);
    }
    else
    {
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_2,   0u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_1,   0u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1, 100u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4, 100u);
    }
}


void led_driver_set(led_id_t id, bool state)
{
    // Comfort :
    // id of ENUM --> integer that maps on USER_INTERFACE_LED array

    if (id >= LED_COUNT) { return; }

    /* C2 (disable class): pin logic is inverted — HIGH = LED OFF, LOW = LED ON 
    if 0 <= id <= 2 we have ENABLE class (C1) for which logic is not inverted thus STATE
    else    id is upper or equal to 3 and then (!STATE) as pin logic inverted */
    
    bool pin_state = (id >= LED_DIS_1) ? !state : state;

    if (pin_state) {
        gpio_pin_set(USER_INTERFACE_LED[id].gpio_pin);
    } else {
        gpio_pin_reset(USER_INTERFACE_LED[id].gpio_pin);
    }
}

/* Only to see difference in terms of BLINK */

void blue_strip_active(bool active_trigger)
{
    if (active_trigger)
    {
        /* C1 — colour: blue only */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2, 100u); /* blue  ON  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1,   0u); /* green OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2,   0u); /* red   OFF */

        /* C2 — all DIS ON (0 % = LOW = segment enabled) */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3,   0u); /* DIS1 PA10 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2,   0u); /* DIS2 PA9  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1,   0u); /* DIS3 PA8  */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4,   0u); /* DIS4 PC9  */
    }
    else
    {
        /* C1 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2,   0u); /* blue  OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1,   0u); /* green OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2,   0u); /* red   OFF */
        /* C2 OFF (100 % = HIGH = segment disabled) */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3, 100u); /* DIS1 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2, 100u); /* DIS2 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1, 100u); /* DIS3 OFF */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4, 100u); /* DIS4 OFF */
    }
}


void white_customized(void)
{
    // old test just to see difference in terms of BLINK
    
    /* GPIO-only white: all pins re-initialised as GPIO_OUTPUT,
     * bypassing the PWM timer entirely (same approach as old led_driver_init).
     * C1 enables driven HIGH (active HIGH → LED ON).
     * C2 disables driven LOW  (active LOW  → segment enabled). */

    // const gpio_pin_config_t gpio_out_cfg = {
    //    .init_state  = false,
    //    .type        = GPIO_OUTPUT,
    //    .pull        = NO_PULL,
    //    .output_conf = PUSH_PULL,
    //};

    //for (uint8_t i = 0u; i < (uint8_t)LED_COUNT; i++) {
    //    gpio_init(&USER_INTERFACE_LED[i], &gpio_out_cfg);
    //}

    /* C1 — all RGB ON */
    //gpio_pin_set(USER_INTERFACE_LED[LED_RGB_BLUE_EN].gpio_pin);
    //gpio_pin_set(USER_INTERFACE_LED[LED_RGB_GREEN_EN].gpio_pin);
    //gpio_pin_set(USER_INTERFACE_LED[LED_RGB_RED_EN].gpio_pin);

    /* C2 — all segments enabled */
    //gpio_pin_reset(USER_INTERFACE_LED[LED_DIS_1].gpio_pin);
    //gpio_pin_reset(USER_INTERFACE_LED[LED_DIS_2].gpio_pin);
    //gpio_pin_reset(USER_INTERFACE_LED[LED_DIS_3].gpio_pin);
    //gpio_pin_reset(USER_INTERFACE_LED[LED_DIS_4].gpio_pin);
    
    
    /* Reduced Duty on all channels for visual effect different from white_strip_active */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_12, PWM_TIM_CHANNEL_2, 50u); /* blue  50 % */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_1, 50u); /* green 50 % */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3,  PWM_TIM_CHANNEL_2, 50u); /* red   50 % */

    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_3,  0u); /* DIS1 ON */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_2,  0u); /* DIS2 ON */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, PWM_TIM_CHANNEL_1,  0u); /* DIS3 ON */
    pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, PWM_TIM_CHANNEL_4,  0u); /* DIS4 ON */
}