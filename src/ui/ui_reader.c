/* SPDX-License-Identifier: Apache-2.0 */
#include "ui_internal.h"

#include <stdio.h>

#define READER_LINES     5
#define BAR_THICKNESS    3
#define PERCENT_RESERVE  44     /* room for "100%" right of the bar */

/*
 * lv_line keeps a pointer to its points, so they must outlive the screen.
 * Only one reader screen exists at a time, so one static pair is enough.
 */
static lv_point_precise_t dotted_points[2];

void ui_show_book_reader(const char *text, uint8_t progress_percent)
{
    const lv_font_t *font = lv_font_get_default();
    const int32_t line_h = lv_font_get_line_height(font);
    const int32_t w = ui_width();
    const int32_t h = ui_height();
    const int32_t bar_cy = h - 10;                      /* bar centre line */
    const int32_t bar_w = w - (2 * UI_MARGIN) - PERCENT_RESERVE;
    const unsigned int pct = (progress_percent > 100U) ? 100U : progress_percent;
    const int32_t filled = (bar_w * (int32_t)pct) / 100;
    int32_t text_y = (bar_cy - (READER_LINES * line_h) - 4) / 2;
    lv_obj_t *screen = ui_screen_create();
    lv_obj_t *viewport;
    lv_obj_t *body;
    lv_obj_t *dotted;
    lv_obj_t *percent;
    char text_percent[5];                               /* "100%" + NUL */

    if (text_y < 2) {
        text_y = 2;
    }

    /*
     * The text lives in a viewport exactly READER_LINES lines tall. A label
     * draws past its own bounds when its text overflows, but children are
     * always clipped to their parent, so no half-drawn 6th line can show.
     */
    viewport = lv_obj_create(screen);
    lv_obj_remove_style_all(viewport);
    lv_obj_remove_flag(viewport, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(viewport, w - (2 * UI_MARGIN), READER_LINES * line_h);
    lv_obj_set_pos(viewport, UI_MARGIN, text_y);

    body = ui_label(viewport, text, font);
    lv_label_set_long_mode(body, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_width(body, lv_pct(100));

    /* Dotted line across the whole bar; the solid part is drawn over it. */
    dotted_points[0].x = 0;
    dotted_points[0].y = 0;
    dotted_points[1].x = bar_w;
    dotted_points[1].y = 0;
    dotted = lv_line_create(screen);
    lv_obj_remove_style_all(dotted);
    lv_line_set_points(dotted, dotted_points, 2);
    lv_obj_set_pos(dotted, UI_MARGIN, bar_cy);
    lv_obj_set_style_line_width(dotted, BAR_THICKNESS, LV_PART_MAIN);
    lv_obj_set_style_line_color(dotted, UI_BLACK, LV_PART_MAIN);
    lv_obj_set_style_line_dash_width(dotted, 2, LV_PART_MAIN);
    lv_obj_set_style_line_dash_gap(dotted, 4, LV_PART_MAIN);

    if (filled > 0) {
        lv_obj_t *solid = ui_box(screen, filled, BAR_THICKNESS,
                                 UI_BLACK, UI_BLACK, 0, 0);
        lv_obj_set_pos(solid, UI_MARGIN, bar_cy - (BAR_THICKNESS / 2));
    }

    (void)snprintf(text_percent, sizeof(text_percent), "%u%%", pct);
    percent = ui_label(screen, text_percent, ui_font_small());
    lv_obj_align(percent, LV_ALIGN_TOP_RIGHT, -UI_MARGIN,
                 bar_cy - (lv_font_get_line_height(ui_font_small()) / 2));

    ui_screen_present(screen);
}
