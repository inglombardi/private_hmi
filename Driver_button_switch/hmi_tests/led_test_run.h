#ifndef LED_TEST_RUN_H_
#define LED_TEST_RUN_H_

/**
 * @file   led_test_run.h
 * @brief  LED driver manual test entry point -- observation via IAR Live Watch only.
 *
 * Live Watch variables (defined in led_test_run.c):
 *     led_test_phase        -- current test phase
 *     led_test_current_id   -- LED currently driven in walking phase (0-6)
 *     led_test_state        -- current output state (0=OFF, 1=ON)
 *     led_test_cycle        -- total walking-phase step counter
 */

/**
 * @brief  FreeRTOS task entry point for the LED test sequence.
 *
 * Initialises the LED driver, then runs an infinite walking loop that
 * activates each LED strip / bar in turn for LED_TEST_STEP_MS.
 * Intended to be spawned via task_create() after all hardware is ready.
 *
 * @param argument  Unused (required by FreeRTOS task prototype).
 */
/**
 * @brief  Creates and starts the LED test FreeRTOS task.
 *
 * Owns the task handle, stack and configuration. Must be called from
 * main_task_run() after all hardware dependencies are initialised.
 * Calls Error_Handler() if task creation fails.
 */
void led_test_run_init(void);

/**
 * @brief  FreeRTOS task entry point for the LED test sequence.
 *
 * Initialises the LED driver, then runs an infinite walking loop that
 * activates each LED strip / bar in turn for LED_TEST_STEP_MS.
 * Spawned internally by led_test_run_init().
 *
 * @param argument  Unused (required by FreeRTOS task prototype).
 */
void led_test_run(void *argument);

#endif /* LED_TEST_RUN_H_ */
