#ifndef BUTTON_TEST_RUN_H_
#define BUTTON_TEST_RUN_H_

#include "button_driver.h"

/**< Test task body: legge il bottone id, esegue il debounce e aggiorna i Live Watch observables.
 *   Firma FreeRTOS-compatibile -- passare (void*)(uintptr_t)button_id come pvParameters. */
button_state_t get_button(button_id_t button_id);

/**< Inizializza il button driver e crea il task HMI che esegue test_button. */
void init_hmi(void);

#endif /* BUTTON_TEST_RUN_H_ */