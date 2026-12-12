/* SPDX-License-Identifier: Apache-2.0 */
#include "buttons.h"

/*
 * Hardware-specific GPIO setup is intentionally left as a stub until the
 * board's chosen GPIO aliases and active levels are defined in the overlay.
 */
K_MSGQ_DEFINE(button_event_q, sizeof(presenter_button_t), 8, 4);

int buttons_init(void)
{
    return 0;
}

int buttons_get(presenter_button_t *button, k_timeout_t timeout)
{
    if (button == NULL) {
        return -EINVAL;
    }
    return k_msgq_get(&button_event_q, button, timeout);
}
