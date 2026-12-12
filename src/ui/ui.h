/* SPDX-License-Identifier: Apache-2.0 */
#ifndef GRIMORIO_UI_H
#define GRIMORIO_UI_H

#include <stddef.h>
#include <stdint.h>
#include <lvgl.h>

/*
 * View layer of the MVP architecture.
 *
 * The UI is "dumb": every ui_show_*() call builds a brand new LVGL screen
 * from the data it is given and loads it, replacing (and freeing) the
 * previous one. It keeps no navigation state and never calls back into the
 * presenter. The presenter decides WHICH screen is up (ui_screen_t) and
 * WHAT it shows.
 *
 * All calls must be made from the LVGL thread.
 */

typedef enum {
    UI_SCREEN_MENU,
    UI_SCREEN_BOOK_READER,
    UI_SCREEN_BOOK_LIST,
    UI_SCREEN_FLASHCARD_GROUP_LIST,
    UI_SCREEN_FLASHCARD,
    UI_SCREEN_CONNECTING,
    UI_SCREEN_DOWNLOADING,
    UI_SCREEN_SUCCESS,
    UI_SCREEN_FAILURE,
} ui_screen_t;

typedef enum {
    UI_STATUS_CONNECTING,
    UI_STATUS_DOWNLOADING,
    UI_STATUS_SUCCESS,
    UI_STATUS_FAILURE,
} ui_status_t;

typedef struct {
    const char *title;
    uint8_t progress_percent;
} ui_book_entry_t;

typedef struct {
    const char *title;
} ui_group_entry_t;

/* Menu entries, in display order, two per page. */
#define UI_MENU_ITEM_COUNT    4U
/* At most this many rows are drawn by the list screens. */
#define UI_LIST_MAX_ROWS      3U
/* The success / failure icons are meant to stay up this long; the presenter
 * owns the timer, the UI only draws. */
#define UI_STATUS_RESULT_MS   3000U

/*
 * Binds the UI to `display` (which must already have its final rotation and
 * flush callback set) and makes it the LVGL default display. The layout is
 * computed from the display's resolution, so it adapts to 250x122, 212x104...
 */
int ui_init(lv_display_t *display);

/* selected_item: 0 book, 1 book pile, 2 flash cards, 3 search. */
void ui_show_menu(uint8_t selected_item, uint8_t battery_percent);

/* Shows up to 5 lines of `text`; the rest is clipped. */
void ui_show_book_reader(const char *text, uint8_t progress_percent);

/* Shows the first UI_LIST_MAX_ROWS entries. selected_index >= count means
 * "nothing highlighted". Windowing a longer list is the presenter's job. */
void ui_show_book_list(const ui_book_entry_t *entries, size_t count,
                       size_t selected_index);
void ui_show_flashcard_group_list(const ui_group_entry_t *entries, size_t count,
                                  size_t selected_index);

/* Text centered horizontally and vertically. */
void ui_show_flashcard(const char *text);

void ui_show_status(ui_status_t status);

#endif
