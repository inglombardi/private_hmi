/**
 * @file   button_test_run.c
 * @brief  Manual debounce test -- observation via IAR Live Watch only.
 *
 * HOW TO USE
 * ----------
 * 1. Set BUTTON_UNDER_TEST (BUTTON_1 = PB13, BUTTON_2 = PB14).
 * 2. Define BUTTON_TEST_ENABLE (already set in main.c).
 * 3. In IAR Live Watch, add these expressions:
 *        btn_state[0]          -- debounced state of BUTTON_ON  (0=released, 1=pressed)
 *        btn_state[1]          -- debounced state of BUTTON_OFF (0=released, 1=pressed)
 *        btn_press_count[0]    -- filtered press count for BUTTON_ON
 *        btn_press_count[1]    -- filtered press count for BUTTON_OFF
 *        btn_both_pressed      -- true when both buttons pressed simultaneously
 *        btn_dut[0]            -- DuT descriptor for BUTTON_ON
 *        btn_dut[1]            -- DuT descriptor for BUTTON_OFF
 *
 * 
 * * Example in main.c after init_monitoring() write service_manager_test_init();
 * 
 */

#include "button_driver.h"
#include "led_driver.h"
#include "hmi.h"
#include "rtos_task.h"
#include "product_task_config.h"
#include "main.h"
#include "io_action.h"


/* ---- BUTTON task ----------------------------------------------------------- */
/* Task name, priority and stack size are defined in product_task_config.h:
 *   TASK_HMI_NAME, TASK_HMI_PRIORITY, TASK_HMI_STACK_SIZE                    */

#define DEBOUNCE_THRESHOLD       3u

static rtos_task_t button_task;
static uint32_t button_task_stack[TASK_HMI_STACK_SIZE];
static const task_conf_t button_task_config = {
    .p_name     = TASK_HMI_NAME,
    .p_stack    = button_task_stack,
    .priority   = TASK_HMI_PRIORITY,
    .stack_size = TASK_HMI_STACK_SIZE,
};

#define DEBOUNCE_TIME      50u  /* poll + debounce confirmation every 100 ms */

/* ---- Live Watch observables -- one slot per button [BUTTON_ON=0, BUTTON_OFF=1] ---------- */
static volatile button_state_t  btn_state[BUTTON_COUNT];           /**< Debounced state per button           */
static volatile uint8_t         btn_press_count[BUTTON_COUNT];     /**< Debounced press events per button    */
static volatile uint8_t         btn_raw_count[BUTTON_COUNT];       /**< Raw bounce counter per button        */
static volatile button_config_t btn_dut[BUTTON_COUNT];             /**< DuT descriptor per button (Live Watch) */
static volatile bool            btn_both_pressed = false;          /**< True when both buttons pressed simultaneously */
/* -------------------------------------------------------------------------- */

static button_state_t get_button(button_id_t button_id);
static void poll_all_buttons(button_state_t *p_button_state);

/**
 * @brief  Sample and debounce a single button.
 *         Each button has its own independent bounce counter and state.
 * @return Debounced state (BUTTON_STATE_PRESSED / BUTTON_STATE_RELEASED).
 */
static button_state_t get_button(button_id_t button_id)
{
    if (button_id >= BUTTON_COUNT)
    {
        return BUTTON_STATE_RELEASED;
    }

    bool raw = button_driver_read_raw(button_id);

    /* Keep per-button DuT descriptor in sync */
    btn_dut[button_id].id            = (uint8_t)button_id + 1u; /* 1-based */

    if (raw == true)
    {
        if (btn_raw_count[button_id] < DEBOUNCE_THRESHOLD)
        {
            btn_raw_count[button_id] ++;
        }
        else
        {
            /* Stable pressed state confirmed */
            if (btn_state[button_id] != BUTTON_STATE_PRESSED)
            {
                btn_state[button_id] = BUTTON_STATE_PRESSED;
                btn_press_count[button_id]++;
            }
            btn_raw_count[button_id] = 0u;
        }
    }
    else
    {
        btn_state[button_id]    = BUTTON_STATE_RELEASED;
        btn_raw_count[button_id] = 0u;
    }

    return btn_state[button_id];
}

/**
 * @brief  Poll all buttons in one call and detect simultaneous presses.
 *         Observe btn_both_pressed in IAR Live Watch.
 *      poll_all_buttons() only writes to btn_both_pressed, 
 *      which is an IAR observable Live Watch THUS is never read or checked 
 *      by any sequence logic.
 *
 *      Constraint: |poll_all_buttons() updates btn_press_count[0] and [1] independently|
 *      Example:
 *        RELAY excites:  if btn_press_count[BUTTON_ON] != prev_on_press_count 
 *                              => io_action_on_sequence() => BUTTON_ON only
 *        TRIP  excites:  if btn_press_count[BUTTON_OFF] != prev_off_press_count 
 *                              => io_action_off_sequence() => BUTTON_OFF only
 * 
 */
static void poll_all_buttons(button_state_t *p_button_state)
{
    for (uint8_t i = 0u; i < (uint8_t)BUTTON_COUNT; i++)
    {
        p_button_state[i] = get_button((button_id_t)i);
    }
}

void test_button(void *argument)
{
    button_state_t states[BUTTON_COUNT];

    for (;;)
    {
        poll_all_buttons(states);

        // IF YOU WANT TO ONLY TEST OFF SEQUENCE, COMMENT OUT THE FOLLOWING BLOCK
        /* BUTTON_ON press edge: every new confirmed press triggers the ON sequence. */
        if (states[BUTTON_ON] == BUTTON_STATE_PRESSED)
         {
             io_action_on_sequence();
         }

        /* BUTTON_OFF press edge: every new confirmed press triggers the OFF sequence. */
        if (states[BUTTON_OFF] == BUTTON_STATE_PRESSED)
        {
            io_action_off_sequence();
        }

        task_delay(DEBOUNCE_TIME);
    }
}


void init_hmi(void)
{
    button_driver_init();
    led_driver_init();
    
    task_create(&button_task, test_button, NULL, &button_task_config);
    if (NULL == button_task.handle)
    {
        Error_Handler();
    }
}
