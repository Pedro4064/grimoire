/* SPDX-License-Identifier: Apache-2.0 */
#ifndef GRIMORIO_UI_INTERNAL_H
#define GRIMORIO_UI_INTERNAL_H

#include "ui.h"

#define UI_BLACK        lv_color_black()
#define UI_WHITE        lv_color_white()

/* Outer margin shared by every screen. */
#define UI_MARGIN       6

/* Icons are drawn on a fixed square grid. */
#define UI_ICON_SIZE    40

typedef enum {
    UI_ICON_BOOK,
    UI_ICON_BOOK_STACK,
    UI_ICON_FLASHCARDS,
    UI_ICON_SEARCH,
    UI_ICON_WIFI,
    UI_ICON_DOWNLOAD,
    UI_ICON_CHECK,
    UI_ICON_CROSS,
} ui_icon_t;

/* Size of the display the UI is bound to. */
int32_t ui_width(void);
int32_t ui_height(void);

/* A blank white, non-scrolling screen. Hand it to ui_screen_present(). */
lv_obj_t *ui_screen_create(void);

/* Get the custom font */
const lv_font_t *ui_font_text_get(void);

/* Loads `screen` and deletes the screen it replaces. */
void ui_screen_present(lv_obj_t *screen);

/* Black, borderless, padding-free label; font == NULL uses the default font.
 * Size and long mode are left to the caller. */
lv_obj_t *ui_label(lv_obj_t *parent, const char *text, const lv_font_t *font);

/* Small font for battery / percentages (falls back to the default font when
 * Montserrat 10 is not compiled in). */
const lv_font_t *ui_font_small(void);

/* Plain rectangle. Children are positioned relative to its border box
 * content, so prefer lv_obj_align() for centering. */
lv_obj_t *ui_box(lv_obj_t *parent, int32_t w, int32_t h,
                 lv_color_t fill, lv_color_t border, int32_t border_w,
                 int32_t radius);

/* Creates a UI_ICON_SIZE square icon drawn in `color`. */
lv_obj_t *ui_icon_create(lv_obj_t *parent, ui_icon_t icon, lv_color_t color);

#endif
