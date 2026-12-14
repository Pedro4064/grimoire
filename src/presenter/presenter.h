/* SPDX-License-Identifier: Apache-2.0 */
#ifndef GRIMORIO_PRESENTER_H
#define GRIMORIO_PRESENTER_H

#include <stdint.h>
#include "ui/ui.h"
#include "zephyr/kernel.h"

extern struct k_msgq presenter_event_msg_q;

typedef enum presenter_button_press{
    PRESENTER_BUTTON_NEXT,
    PRESENTER_BUTTON_SELECT,
    PRESENTER_BUTTON_BACK,
} presenter_button_t;

typedef struct {
    ui_screen_t screen;
    uint8_t menu_selection;
    size_t list_selection;
    uint8_t battery_percent;
} presenter_state_t;

enum presenter_event_type{
    PRESENTER_EVENT_BTN_PRESSED,
};

struct presenter_event_msg{
    enum presenter_event_type event;
    union {
        enum presenter_button_press btn;
    } data;
};

void presenter_init(void);
void presenter_handle_button(presenter_button_t button);
void presenter_set_battery(uint8_t percent);
void presenter_show_book(const char *text, uint8_t progress);
void presenter_show_flashcard(const char *text);
void presenter_set_status(ui_status_t status);
void presenter_task(void *arg_1, void *arg_2, void *arg_3);
const presenter_state_t *presenter_get_state(void);

#endif
