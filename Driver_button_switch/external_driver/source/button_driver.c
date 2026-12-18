#include "button_driver.h"
#include "product_pin_config.h"

typedef struct {
    button_state_t stable;      /**< Debounced stable state                          */
    bool           raw_prev;    /**< Last sampled raw level                          */
    bool           debouncing;  /**< Waiting for confirmation sample (next 100 ms)   */
} button_ctx_t;

static button_ctx_t g_btn[BUTTON_COUNT]; // button array

void button_driver_init(void)
{
  // Common configuration
    const gpio_pin_config_t default_cfg = {
        .init_state  = false,           /* Not pressed */
        .type        = GPIO_INPUT,      /* Button acquires stimulus */
        .pull        = NO_PULL,         // PULL_UP,  /* active-low: HIGH=released, LOW=pressed */
        .output_conf = PUSH_PULL,
    };

   // Buttons init
    gpio_init(&BUTTON[BUTTON_ON], &default_cfg);
    gpio_init(&BUTTON[BUTTON_OFF], &default_cfg);

    for (uint8_t i = 0u; i < BUTTON_COUNT; i++) {
        g_btn[i] = (button_ctx_t){ BUTTON_STATE_RELEASED, false, false };
    }
}

bool button_driver_read_raw(button_id_t id)
{
    if (id >= BUTTON_COUNT) { return false; }
    return gpio_pin_read(BUTTON[id].gpio_pin);  /* NC button: rest=LOW(GND), press=HIGH(pull-up) */
}

void button_driver_update(void)
{
    for (uint8_t i = 0u; i < BUTTON_COUNT; i++)
    {
        bool raw = button_driver_read_raw((button_id_t)i);

        if (raw != g_btn[i].raw_prev)
        {
            /* Edge detected: record and wait one more poll to confirm */
            g_btn[i].raw_prev   = raw;
            g_btn[i].debouncing = true;
        }
        else if (g_btn[i].debouncing)
        {
            /* Same level for two consecutive 100 ms polls: state is stable */
            g_btn[i].stable     = raw ? BUTTON_STATE_PRESSED : BUTTON_STATE_RELEASED;
            g_btn[i].debouncing = false;
        }
    }
}

button_state_t button_driver_get_state(button_id_t id)
{
    if (id >= BUTTON_COUNT) { return BUTTON_STATE_RELEASED; }
    return g_btn[id].stable;
}