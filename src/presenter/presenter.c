/* SPDX-License-Identifier: Apache-2.0 */
#include "presenter/presenter.h"
#include "ui/ui.h"
#include "zephyr/kernel.h"
#include <stddef.h>
#include <stdint.h>
#include <zephyr/logging/log.h>
#include <zephyr/logging/log_ctrl.h>

LOG_MODULE_REGISTER(PRESENTER, LOG_LEVEL_DBG);

static presenter_state_t presenter_state;

K_MSGQ_DEFINE(presenter_event_msg_q, sizeof(struct presenter_event_msg),5,4);

static const ui_book_entry_t books[] = {
    { "Call of Cthulhu", 15 },
    { "The Fellowship of the Ring", 30 },
    { "The Martian", 5 },
};

static const ui_group_entry_t groups[] = {
    { "Kanji" },
    { "Katakana" },
    { "Japanese Words" },
};

static uint32_t wrapping_increment(uint32_t current, uint32_t max)
{
    return (current + 1)%max;
}

static void render(void)
{
    switch (presenter_state.screen) {
    case UI_SCREEN_MENU:
        ui_show_menu(presenter_state.menu_selection, presenter_state.battery_percent);
        break;
    case UI_SCREEN_BOOK_LIST:
        ui_show_book_list(books, 3, presenter_state.list_selection);
        break;
    case UI_SCREEN_FLASHCARD_GROUP_LIST:
        ui_show_flashcard_group_list(groups, 3, presenter_state.list_selection);
        break;

    case UI_SCREEN_CONNECTING:
        ui_show_status(UI_STATUS_CONNECTING);
    default:
        break;
    }
}

void presenter_init(void)
{
    presenter_state.screen = UI_SCREEN_MENU;
    presenter_state.menu_selection = 0;
    presenter_state.list_selection = 0;
    presenter_state.battery_percent = 100;
    render();
}

void presenter_handle_button(presenter_button_t button)
{
    LOG_ERR("presenter button handler called");
    if (button == PRESENTER_BUTTON_BACK) {
        presenter_state.screen = UI_SCREEN_MENU;
        render();
        return;
    }

    switch (presenter_state.screen) {
        case UI_SCREEN_MENU:
            if (button == PRESENTER_BUTTON_NEXT) {
                presenter_state.menu_selection = wrapping_increment(presenter_state.menu_selection, UI_MENU_ITEM_COUNT);
            } else if (button == PRESENTER_BUTTON_SELECT) {
                presenter_state.list_selection = 0;
                switch (presenter_state.menu_selection) {
                    case 0:
                        presenter_state.screen = UI_SCREEN_BOOK_READER;
                        break;
                    case 1:
                        presenter_state.screen = UI_SCREEN_BOOK_LIST;
                        break;
                    case 2:
                        presenter_state.screen = UI_SCREEN_FLASHCARD_GROUP_LIST;
                        break;
                    case 3:
                        presenter_state.screen = UI_SCREEN_CONNECTING;
                        // TODO: Add the call for the opds subsystem to start wifi connection
                        break;
                }
            }
            break;

        case UI_SCREEN_BOOK_LIST:
        case UI_SCREEN_FLASHCARD_GROUP_LIST: {
            size_t count = 3U;
            if (button == PRESENTER_BUTTON_NEXT &&
                    (presenter_state.list_selection + 1U) < count) {
                presenter_state.list_selection++;
            } else if (button == PRESENTER_BUTTON_SELECT) {
                if (presenter_state.screen == UI_SCREEN_BOOK_LIST) {
                    presenter_state.screen = UI_SCREEN_BOOK_READER;
                    ui_show_book_reader("Book content supplied by the model.",
                                        books[presenter_state.list_selection].progress_percent);
                } else {
                    presenter_state.screen = UI_SCREEN_FLASHCARD;
                    ui_show_flashcard("みず");
                }
                return;
            }
            break;
        }

    default:
        return;
    }

    render();
}

void presenter_set_battery(uint8_t percent)
{
    presenter_state.battery_percent = percent > 100U ? 100U : percent;
    if (presenter_state.screen == UI_SCREEN_MENU) render();
}

void presenter_show_book(const char *text, uint8_t progress)
{
    presenter_state.screen = UI_SCREEN_BOOK_READER;
    ui_show_book_reader(text, progress);
}

void presenter_show_flashcard(const char *text)
{
    presenter_state.screen = UI_SCREEN_FLASHCARD;
    ui_show_flashcard(text);
}

void presenter_set_status(ui_status_t status)
{
    switch (status) {
    case UI_STATUS_CONNECTING: presenter_state.screen = UI_SCREEN_CONNECTING; break;
    case UI_STATUS_DOWNLOADING: presenter_state.screen = UI_SCREEN_DOWNLOADING; break;
    case UI_STATUS_SUCCESS: presenter_state.screen = UI_SCREEN_SUCCESS; break;
    case UI_STATUS_FAILURE: presenter_state.screen = UI_SCREEN_FAILURE; break;
    default: return;
    }
    ui_show_status(status);
}

const presenter_state_t *presenter_get_state(void)
{
    return &presenter_state;
}

void presenter_task(void *arg_1, void *arg_2, void *arg_3)
{
    LOG_ERR("presenter task called");
    static struct presenter_event_msg event = {0};
    while (1) {
        (void)k_msgq_get(&presenter_event_msg_q, &event, K_FOREVER);
        LOG_ERR("presenter received msg %d", event.event);
        switch (event.event) {
            case PRESENTER_EVENT_BTN_PRESSED:
                LOG_INF("BTN PRESSED: %d", event.data.btn);
                presenter_handle_button(event.data.btn);
                break;
        }
    }
}
