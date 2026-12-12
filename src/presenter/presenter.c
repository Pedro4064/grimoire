/* SPDX-License-Identifier: Apache-2.0 */
#include "presenter.h"
#include <stddef.h>

static presenter_state_t s;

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

static void render(void)
{
    switch (s.screen) {
    case UI_SCREEN_MENU:
        ui_show_menu(s.menu_selection, s.battery_percent);
        break;
    case UI_SCREEN_BOOK_LIST:
        ui_show_book_list(books, 3, s.list_selection);
        break;
    case UI_SCREEN_FLASHCARD_GROUP_LIST:
        ui_show_flashcard_group_list(groups, 3, s.list_selection);
        break;
    default:
        break;
    }
}

void presenter_init(void)
{
    s.screen = UI_SCREEN_MENU;
    s.menu_selection = 0;
    s.list_selection = 0;
    s.battery_percent = 100;
    render();
}

void presenter_handle_button(presenter_button_t button)
{
    if (button == PRESENTER_BUTTON_BACK) {
        s.screen = UI_SCREEN_MENU;
        render();
        return;
    }

    switch (s.screen) {
    case UI_SCREEN_MENU:
        if (button == PRESENTER_BUTTON_UP) {
            s.menu_selection = (s.menu_selection == 0U) ? 3U :
                               (uint8_t)(s.menu_selection - 1U);
        } else if (button == PRESENTER_BUTTON_DOWN) {
            s.menu_selection = (uint8_t)((s.menu_selection + 1U) % 4U);
        } else if (button == PRESENTER_BUTTON_SELECT) {
            s.list_selection = 0;
            if (s.menu_selection == 0U || s.menu_selection == 1U) {
                s.screen = UI_SCREEN_BOOK_LIST;
            } else if (s.menu_selection == 2U) {
                s.screen = UI_SCREEN_FLASHCARD_GROUP_LIST;
            } else {
                s.screen = UI_SCREEN_CONNECTING;
                ui_show_status(UI_STATUS_CONNECTING);
                return;
            }
        }
        break;

    case UI_SCREEN_BOOK_LIST:
    case UI_SCREEN_FLASHCARD_GROUP_LIST: {
        size_t count = 3U;
        if (button == PRESENTER_BUTTON_UP && s.list_selection > 0U) {
            s.list_selection--;
        } else if (button == PRESENTER_BUTTON_DOWN &&
                   (s.list_selection + 1U) < count) {
            s.list_selection++;
        } else if (button == PRESENTER_BUTTON_SELECT) {
            if (s.screen == UI_SCREEN_BOOK_LIST) {
                s.screen = UI_SCREEN_BOOK_READER;
                ui_show_book_reader("Book content supplied by the model.",
                                    books[s.list_selection].progress_percent);
            } else {
                s.screen = UI_SCREEN_FLASHCARD;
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
    s.battery_percent = percent > 100U ? 100U : percent;
    if (s.screen == UI_SCREEN_MENU) render();
}

void presenter_show_book(const char *text, uint8_t progress)
{
    s.screen = UI_SCREEN_BOOK_READER;
    ui_show_book_reader(text, progress);
}

void presenter_show_flashcard(const char *text)
{
    s.screen = UI_SCREEN_FLASHCARD;
    ui_show_flashcard(text);
}

void presenter_set_status(ui_status_t status)
{
    switch (status) {
    case UI_STATUS_CONNECTING: s.screen = UI_SCREEN_CONNECTING; break;
    case UI_STATUS_DOWNLOADING: s.screen = UI_SCREEN_DOWNLOADING; break;
    case UI_STATUS_SUCCESS: s.screen = UI_SCREEN_SUCCESS; break;
    case UI_STATUS_FAILURE: s.screen = UI_SCREEN_FAILURE; break;
    default: return;
    }
    ui_show_status(status);
}

const presenter_state_t *presenter_get_state(void)
{
    return &s;
}
