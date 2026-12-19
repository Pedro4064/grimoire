/* SPDX-License-Identifier: Apache-2.0 */
#include "ui/ui_internal.h"

void ui_show_flashcard(const char *text)
{
    lv_obj_t *screen = ui_screen_create();
    lv_obj_t *label = ui_label(screen, text, NULL);

    /* Fixed width + content height: the label is exactly as tall as its
     * wrapped text, so centering the label centers the text on both axes. */
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_width(label, ui_width() - (2 * UI_MARGIN));
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_center(label);

    ui_screen_present(screen);
}
