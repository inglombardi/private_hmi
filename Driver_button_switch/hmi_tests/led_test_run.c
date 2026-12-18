/**
 * @file   led_test_run.c
 * @brief  LED driver manual test -- observation via IAR Live Watch only.
 *
 * HOW TO USE
 * ----------
 * In IAR Live Watch, add:
 *     led_test_phase        -- current test phase (see table below)
 *     led_test_current_id   -- LED currently driven in walking phase (0-6)
 *     led_test_state        -- current output state (0=OFF, 1=ON)
 *     led_test_cycle        -- total walking-phase step counter
 *
 * PHASE TABLE
 * -----------
 *   --- ONE-SHOT SEQUENCE (runs once at startup) ---
 *   1  INIT    : led_driver_init(); ALL LEDs OFF
 *                C1 (EN)  -> LOW  = OFF
 *                C2 (DIS) -> HIGH = OFF (active-LOW disabled)
 *   2  EN_ON   : all 3 RGB Enable lines ON simultaneously (white)
 *   3  EN_OFF  : all 3 RGB Enable lines OFF
 *   4  RED     : LED_RGB_RED_EN ON alone
 *   5  GREEN   : LED_RGB_GREEN_EN ON alone
 *   6  BLUE    : LED_RGB_BLUE_EN ON alone
 *   7  DIS_1   : LED_DIS_1 (PA10) ON alone
 *   8  DIS_2   : LED_DIS_2 (PA9)  ON alone
 *   9  DIS_3   : LED_DIS_3 (PA8)  ON alone
 *  10  DIS_4   : LED_DIS_4 (PC9)  ON alone
 *  11  ALL_ON  : all 7 LEDs ON together
 *  12  ALL_OFF : all 7 LEDs OFF
 *
 *   --- INFINITE WALKING LOOP (cycles forever after phase 12) ---
 *  13  WALK    : each LED ON for LED_TEST_STEP_MS, then OFF, then next
 *               observe led_test_current_id / led_test_state / led_test_cycle
 *
 * No printf. No serial terminal. Stack-safe.
 *
 * Example in main.c before after init_monitoring() : write led_test_run_init();
 */

#include "led_driver.h"
#include "led_test_run.h"
#include "rtos_task.h"
#include "product_hw_conf.h"
#include "main.h"


///LED Test task
#define TASK_LED_TEST_NAME                              "LED Test Task"
#define TASK_LED_TEST_PRIORITY                          10
#define TASK_LED_TEST_STACK_SIZE                        256

/* ---- USER CONFIGURATION ------------------------------------------------- */
#define LED_TEST_STEP_MS    1000u   /**< Duration of each step (ms) */
/* ------------------------------------------------------------------------- */

/* ---- Task resources (owned here, not in main) --------------------------- */
static rtos_task_t       led_test_task;
static uint32_t          led_test_task_stack[TASK_LED_TEST_STACK_SIZE];

static const task_conf_t led_test_task_config =
{
    .p_name     = TASK_LED_TEST_NAME,
    .p_stack    = led_test_task_stack,
    .priority   = TASK_LED_TEST_PRIORITY,
    .stack_size = sizeof(led_test_task_stack)
};
/* ------------------------------------------------------------------------- */

/* ---- Live Watch observables --------------------------------------------- */
static volatile uint8_t   led_test_phase      = 0u;
static volatile led_id_t  led_test_current_id = (led_id_t)0;
static volatile bool      led_test_state      = false;
static volatile uint32_t  led_test_cycle      = 0u;
/* ------------------------------------------------------------------------- */

void led_test_run_init(void)
{
    task_create(&led_test_task, led_test_run, NULL, &led_test_task_config);
    if (NULL == led_test_task.handle)
    {
        Error_Handler();
    }
}

void led_test_run(void *argument)
{
    /* ------------------------------------------------------------------ */
    /* PHASE 1 -- INIT: all LEDs OFF                                       */
    /* ------------------------------------------------------------------ */
    led_test_phase = 1u;
    led_driver_init();

    /* ================================================================== */
    /* PHASE 13 -- WALKING LOOP (infinite)                                 */
    /* One LED ON at a time; previous LED is turned OFF before the next.  */
    /* ================================================================== */
    led_test_phase = 13u;
    for (;;)
    {
        led_test_cycle++;

        /* --- green strip --- */
        green_strip_active(true);
        task_delay(LED_TEST_STEP_MS);
        green_strip_active(false);
        task_delay(LED_TEST_STEP_MS);

        /* --- red strip --- */
        red_strip_active(true);
        task_delay(LED_TEST_STEP_MS);
        red_strip_active(false);
        task_delay(LED_TEST_STEP_MS);

        /* --- blue strip --- */
        blue_strip_active(true);
        task_delay(LED_TEST_STEP_MS);
        blue_strip_active(false);
        task_delay(LED_TEST_STEP_MS);

        /* --- yellow strip --- */
        yellow_strip_active(true);
        task_delay(LED_TEST_STEP_MS);
        yellow_strip_active(false);
        task_delay(LED_TEST_STEP_MS);

        /* --- white strip --- */
        white_strip_active(true);
        task_delay(LED_TEST_STEP_MS);
        white_strip_active(false);
        task_delay(LED_TEST_STEP_MS);

        /* --- progressive bar UP (4 steps x 500 ms) --- */
        progressive_bar_up_active(true);                              /* step 1 */
        task_delay(500u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 3u,  60u); /* step 2: DIS1 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 2u,   0u); /* step 2: DIS2 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 1u, 100u); /* step 2: DIS3 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, 4u, 100u); /* step 2: DIS4 */
        task_delay(500u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 3u,  80u); /* step 3: DIS1 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 2u,  60u); /* step 3: DIS2 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 1u,   0u); /* step 3: DIS3 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, 4u, 100u); /* step 3: DIS4 */
        task_delay(500u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 3u,  95u); /* step 4: DIS1 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 2u,  80u); /* step 4: DIS2 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 1u,  60u); /* step 4: DIS3 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, 4u,   0u); /* step 4: DIS4 */
        task_delay(500u);
        progressive_bar_up_active(false);
        task_delay(LED_TEST_STEP_MS);

        /* --- progressive bar DOWN (4 steps x 500 ms) --- */
        progressive_bar_down_active(true);                            /* step 1 */
        task_delay(500u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 3u, 100u); /* step 2: DIS1 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 2u, 100u); /* step 2: DIS2 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 1u,   0u); /* step 2: DIS3 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, 4u,  60u); /* step 2: DIS4 */
        task_delay(500u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 3u, 100u); /* step 3: DIS1 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 2u,   0u); /* step 3: DIS2 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 1u,  60u); /* step 3: DIS3 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, 4u,  80u); /* step 3: DIS4 */
        task_delay(500u);
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 3u,   0u); /* step 4: DIS1 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 2u,  60u); /* step 4: DIS2 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_1, 1u,  80u); /* step 4: DIS3 */
        pwm_timer_update_duty_cycle(PWM_TIMER_INSTANCE_3, 4u,  95u); /* step 4: DIS4 */
        task_delay(500u);
        progressive_bar_down_active(false);
        task_delay(LED_TEST_STEP_MS);
    }
}
