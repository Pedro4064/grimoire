/* SPDX-License-Identifier: Apache-2.0 */
#ifndef GRIMORIO_BUTTONS_H
#define GRIMORIO_BUTTONS_H

#include <zephyr/kernel.h>
#include "presenter/presenter.h"

/*
 * GPIO callbacks should enqueue these events. The LVGL thread consumes them
 * and calls presenter_handle_button(); never call LVGL from GPIO ISR context.
 */
int buttons_init(void);
int buttons_get(presenter_button_t *button, k_timeout_t timeout);

#endif
