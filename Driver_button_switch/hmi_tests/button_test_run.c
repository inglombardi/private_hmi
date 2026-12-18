/**
 * @file   button_test_run.c
 * @brief  Manual debounce test -- observation via IAR Live Watch only.
 *
 * HOW TO USE
 * ----------
 * 1. Set BUTTON_UNDER_TEST (BUTTON_1 = PB13, BUTTON_2 = PB14).
 * 2. Define BUTTON_TEST_ENABLE (already set in main.c).
 * 3. In IAR Live Watch, add these expressions:
 *        btn_test_stable       -- debounced state  (0=released, 1=pressed)
 *        btn_test_raw          -- raw GPIO level   (0=released, 1=pressed)
 *        btn_test_bounces      -- raw edge count since last stable transition
 *        btn_test_press_count  -- filtered (debounced) press count
 *
 * No printf. No serial terminal. Stack-safe.
 * 
 * * Example in main.c after init_monitoring() write service_manager_test_init();
 * 
 */

#include "button_driver.h"
#include "button_test_run.h"
#include "rtos_task.h"
#include "product_task_config.h"
#include "main.h"


/* ---- BUTTON task ----------------------------------------------------------- */
#define TASK_BUTTON_STACK_SIZE  256u
#define TASK_BUTTON_PRIORITY    60u
#define TASK_BUTTON_NAME        "hmi_task"

#define DEBONCE_THRESHOLD       3u

static rtos_task_t       button_task;
static StackType_t       button_task_stack[TASK_BUTTON_STACK_SIZE];
static const task_conf_t button_task_config = {
    .p_name     = TASK_BUTTON_NAME,
    .p_stack    = button_task_stack,
    .priority   = TASK_BUTTON_PRIORITY,
    .stack_size = sizeof(button_task_stack),
};

/* ---- USER CONFIGURATION ------------------------------------------------- */
#define BUTTON_UNDER_TEST     BUTTON_ON   /* BUTTON_1=PB13, 
                                            BUTTON_2=PB14 */
/* ------------------------------------------------------------------------- */

#define DEBOUNCE_TIME      50u  /* poll + debounce confirmation every 100 ms */

/* ---- Live Watch observables (static volatile -- always addressable) ------ */
static button_state_t           btn_test_raw         = BUTTON_STATE_RELEASED;  /**< Raw GPIO level (true = pressed)        */
static volatile uint8_t        btn_test_bounces     = 0u;     /**< Transitions counted in bounce window   */
static volatile uint8_t        bounce_count         = 0u;     /**< Raw transitions inside debounce window */
static volatile button_config_t btn_dut = {              /**< DuT config -- observable in Live Watch */
    .id             = (uint8_t)BUTTON_UNDER_TEST + 1u,  /* 1-based: BUTTON_ON=1, BUTTON_OFF=2       */
    .tracked_state  = BUTTON_STATE_RELEASED,
    .pressure_count = 0u,
};
/* -------------------------------------------------------------------------- */

void test_button(void *argument)
{
    (void)argument;

    for (;;)
    {
        get_button(BUTTON_ON);

        task_delay(DEBOUNCE_TIME);
    }
}

button_state_t get_button(button_id_t button_id)
{
        bool raw = button_driver_read_raw(button_id);

        /* Keep DuT descriptor in sync with the button being sampled */
        btn_dut.id            = (uint8_t)button_id + 1u; /* 1-based */
        btn_dut.tracked_state = raw ? BUTTON_STATE_PRESSED : BUTTON_STATE_RELEASED;

        if (raw == true)
        {
            if (bounce_count < DEBONCE_THRESHOLD)
            {
                bounce_count++;
            }
            else
            {
                /* Stable pressed state confirmed */
                btn_test_raw = BUTTON_STATE_PRESSED;
                btn_dut.pressure_count++;
                bounce_count = 0u;
            }
        }
        else
        {
            btn_test_raw = BUTTON_STATE_RELEASED;
            bounce_count = 0u;
        }
        return btn_test_raw;
}

void init_hmi(void)
{
    button_driver_init();
    task_create(&button_task, test_button, (void *)(uintptr_t)BUTTON_UNDER_TEST, &button_task_config);
    if (NULL == button_task.handle)
    {
        Error_Handler();
    }
}
