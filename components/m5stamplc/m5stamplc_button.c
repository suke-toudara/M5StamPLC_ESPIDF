#include "m5stamplc_button.h"
#include "m5stamplc_ioe_a.h"
#include "esp_timer.h"

#define DEBOUNCE_US (20 * 1000) /* 20ms */
#define NUM_BTN     3

typedef struct {
    bool raw_last;      /* last raw sample, used to detect bounce */
    bool stable;        /* debounced state */
    bool was_pressed;   /* edge flag, valid until next update() */
    bool was_released;  /* edge flag, valid until next update() */
    int64_t change_us;  /* timestamp of the last raw transition */
} btn_state_t;

static btn_state_t s_btn[NUM_BTN];

void m5stamplc_button_init(void)
{
    for (int i = 0; i < NUM_BTN; i++) {
        s_btn[i] = (btn_state_t){0};
    }
}

void m5stamplc_button_update(void)
{
    uint8_t raw   = m5stamplc_ioe_a_read_buttons_raw(); /* bit0=A, bit1=B, bit2=C, pressed=1 */
    int64_t now   = esp_timer_get_time();

    for (int i = 0; i < NUM_BTN; i++) {
        bool raw_now       = (raw & (1u << i)) != 0;
        btn_state_t *b     = &s_btn[i];
        b->was_pressed     = false;
        b->was_released    = false;

        if (raw_now != b->raw_last) {
            b->raw_last = raw_now;
            b->change_us = now;
        } else if (raw_now != b->stable && (now - b->change_us) >= DEBOUNCE_US) {
            b->stable = raw_now;
            if (raw_now) {
                b->was_pressed = true;
            } else {
                b->was_released = true;
            }
        }
    }
}

bool m5stamplc_button_is_pressed(m5stamplc_btn_t btn)
{
    if ((int)btn < 0 || (int)btn >= NUM_BTN) {
        return false;
    }
    return s_btn[btn].stable;
}

bool m5stamplc_button_was_pressed(m5stamplc_btn_t btn)
{
    if ((int)btn < 0 || (int)btn >= NUM_BTN) {
        return false;
    }
    return s_btn[btn].was_pressed;
}

bool m5stamplc_button_was_released(m5stamplc_btn_t btn)
{
    if ((int)btn < 0 || (int)btn >= NUM_BTN) {
        return false;
    }
    return s_btn[btn].was_released;
}
