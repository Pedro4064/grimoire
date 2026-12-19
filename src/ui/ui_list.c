/* SPDX-License-Identifier: Apache-2.0 */
#include "ui/ui_internal.h"

#include <stdio.h>

#define ROW_GAP       4
#define ROW_PAD       8        /* text inset inside a row */
#define ROW_BORDER    2
#define ROW_RADIUS    6
#define PERCENT_W     40       /* room reserved for "100%" */

typedef struct {
    int32_t top;               /* y of the first row */
    int32_t width;
    int32_t height;
} list_layout_t;

/* UI_LIST_MAX_ROWS equal rows, vertically centered on the screen. */
static list_layout_t list_layout(void)
{
    const int32_t rows = (int32_t)UI_LIST_MAX_ROWS;
    const int32_t h = ui_height();
    list_layout_t l;
    int32_t used;

    l.width = ui_width() - (2 * ROW_GAP);
    l.height = (h - ((rows + 1) * ROW_GAP)) / rows;
    used = (rows * l.height) + ((rows - 1) * ROW_GAP);
    l.top = (h - used) / 2;
    return l;
}

/*
 * One list row. The highlighted row gets a black rounded border; the others
 * keep an invisible (white) border of the same width so the text never moves
 * when the highlight does. A title that does not fit is cut and ends in "...".
 * `percent` may be NULL (flash card groups have none).
 */
static void row_create(lv_obj_t *screen, const list_layout_t *l, size_t index,
                       const char *title, const char *percent, bool selected)
{
    const lv_font_t *font = lv_font_get_default();
    int32_t title_w = l->width - (2 * ROW_BORDER) - (2 * ROW_PAD);
    lv_obj_t *row;
    lv_obj_t *label;

    row = ui_box(screen, l->width, l->height, UI_WHITE,
                 selected ? UI_BLACK : UI_WHITE, ROW_BORDER, ROW_RADIUS);
    lv_obj_set_pos(row, ROW_GAP, l->top + (int32_t)index * (l->height + ROW_GAP));

    if (percent != NULL) {
        lv_obj_t *p = ui_label(row, percent, font);

        lv_obj_align(p, LV_ALIGN_RIGHT_MID, -ROW_PAD, 0);
        title_w -= PERCENT_W;
    }

    label = ui_label(row, title, font);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(label, title_w, lv_font_get_line_height(font)); /* one line */
    lv_obj_align(label, LV_ALIGN_LEFT_MID, ROW_PAD, 0);
}

void ui_show_book_list(const ui_book_entry_t *entries, size_t count,
                       size_t selected_index)
{
    const list_layout_t l = list_layout();
    lv_obj_t *screen = ui_screen_create();
    size_t i;

    if (entries == NULL) {
        count = 0U;
    }
    for (i = 0U; (i < count) && (i < UI_LIST_MAX_ROWS); i++) {
        char percent[5];                /* "100%" + NUL */
        unsigned int p = entries[i].progress_percent;

        (void)snprintf(percent, sizeof(percent), "%u%%", p > 100U ? 100U : p);
        row_create(screen, &l, i, entries[i].title, percent,
                   i == selected_index);
    }

    ui_screen_present(screen);
}

void ui_show_flashcard_group_list(const ui_group_entry_t *entries, size_t count,
                                  size_t selected_index)
{
    const list_layout_t l = list_layout();
    lv_obj_t *screen = ui_screen_create();
    size_t i;

    if (entries == NULL) {
        count = 0U;
    }
    for (i = 0U; (i < count) && (i < UI_LIST_MAX_ROWS); i++) {
        row_create(screen, &l, i, entries[i].title, NULL,
                   i == selected_index);
    }

    ui_screen_present(screen);
}
