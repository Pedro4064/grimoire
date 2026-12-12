/* SPDX-License-Identifier: Apache-2.0 */
#include "ui_internal.h"

#include <errno.h>

LV_FONT_DECLARE(ui_font_text);

int ui_init(lv_display_t *display)
{
    if (display == NULL) {
        return -EINVAL;
    }

    /*
     * Screens are created with lv_obj_create(NULL), which attaches them to
     * the *default* display. If another display exists (e.g. one created by
     * Zephyr's LVGL glue) our screens would silently go there instead of to
     * the e-paper, so make ours the default.
     */
    lv_display_set_default(display);
    return 0;
}

const lv_font_t *ui_font_text_get(void)
{
    return &ui_font_text;
}

int32_t ui_width(void)
{
    return lv_display_get_horizontal_resolution(NULL);
}

int32_t ui_height(void)
{
    return lv_display_get_vertical_resolution(NULL);
}

lv_obj_t *ui_screen_create(void)
{
    lv_obj_t *screen = lv_obj_create(NULL);

    lv_obj_remove_style_all(screen);
    lv_obj_set_size(screen, ui_width(), ui_height());
    lv_obj_set_style_bg_color(screen, UI_WHITE, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    return screen;
}

void ui_screen_present(lv_obj_t *screen)
{
    lv_obj_t *old = lv_screen_active();

    lv_screen_load(screen);

    /* Free the screen we just replaced right away (not lv_obj_delete_async),
     * so at most one screen's worth of objects lives in LVGL's heap. */
    if ((old != NULL) && (old != screen)) {
        lv_obj_delete(old);
    }
}

const lv_font_t *ui_font_small(void)
{
#if LV_FONT_MONTSERRAT_10
    return &lv_font_montserrat_10;
#else
    return lv_font_get_default();
#endif
}

lv_obj_t *ui_label(lv_obj_t *parent, const char *text, const lv_font_t *font)
{
    lv_obj_t *label = lv_label_create(parent);

    lv_obj_remove_style_all(label);
    lv_label_set_text(label, text != NULL ? text : "");
    lv_obj_set_style_text_color(label, UI_BLACK, LV_PART_MAIN);
    lv_obj_set_style_text_font(label, font != NULL ? font : ui_font_text_get(),
                               LV_PART_MAIN);

    return label;
}

lv_obj_t *ui_box(lv_obj_t *parent, int32_t w, int32_t h,
                 lv_color_t fill, lv_color_t border, int32_t border_w,
                 int32_t radius)
{
    lv_obj_t *obj = lv_obj_create(parent);

    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, w, h);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(obj, fill, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(obj, border, LV_PART_MAIN);
    lv_obj_set_style_border_width(obj, border_w, LV_PART_MAIN);
    lv_obj_set_style_radius(obj, radius, LV_PART_MAIN);

    return obj;
}
