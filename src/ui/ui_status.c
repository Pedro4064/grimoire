/* SPDX-License-Identifier: Apache-2.0 */
#include "ui/ui_internal.h"

#define CAPTION_GAP   10

void ui_show_status(ui_status_t status)
{
    const lv_font_t *font = ui_font_text_get();
    const int32_t w = ui_width();
    const int32_t h = ui_height();
    lv_obj_t *screen = ui_screen_create();
    const char *caption = NULL;
    ui_icon_t icon;
    int32_t group_h = UI_ICON_SIZE;
    int32_t y;

    switch (status) {
    case UI_STATUS_CONNECTING:
        icon = UI_ICON_WIFI;
        caption = "Connecting...";
        break;
    case UI_STATUS_DOWNLOADING:
        icon = UI_ICON_DOWNLOAD;
        caption = "Downloading...";
        break;
    case UI_STATUS_SUCCESS:
        icon = UI_ICON_CHECK;
        break;
    case UI_STATUS_FAILURE:
    default:
        icon = UI_ICON_CROSS;
        break;
    }

    /* Icon (+ caption) as one group, centered on the screen. */
    if (caption != NULL) {
        group_h += CAPTION_GAP + lv_font_get_line_height(font);
    }
    y = (h - group_h) / 2;

    lv_obj_set_pos(ui_icon_create(screen, icon, UI_BLACK),
                   (w - UI_ICON_SIZE) / 2, y);

    if (caption != NULL) {
        lv_obj_t *label = ui_label(screen, caption, font);

        lv_obj_set_width(label, w);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_pos(label, 0, y + UI_ICON_SIZE + CAPTION_GAP);
    }

    ui_screen_present(screen);
}
