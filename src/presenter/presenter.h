/* SPDX-License-Identifier: Apache-2.0 */
#ifndef GRIMORIO_PRESENTER_H
#define GRIMORIO_PRESENTER_H

#include <stdint.h>
#include "ui/ui.h"

typedef enum {
    PRESENTER_BUTTON_UP,
    PRESENTER_BUTTON_DOWN,
    PRESENTER_BUTTON_SELECT,
    PRESENTER_BUTTON_BACK,
} presenter_button_t;

typedef struct {
    ui_screen_t screen;
    uint8_t menu_selection;
    size_t list_selection;
    uint8_t battery_percent;
} presenter_state_t;

void presenter_init(void);
void presenter_handle_button(presenter_button_t button);
void presenter_set_battery(uint8_t percent);
void presenter_show_book(const char *text, uint8_t progress);
void presenter_show_flashcard(const char *text);
void presenter_set_status(ui_status_t status);
const presenter_state_t *presenter_get_state(void);

#endif
