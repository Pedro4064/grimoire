/* SPDX-License-Identifier: Apache-2.0 */
#include "ui/ui_internal.h"

#include <stdio.h>

/* Two tiles are visible at a time: items {0,1} or {2,3}. */
#define MENU_PAGE_SIZE   2U

static const ui_icon_t menu_icons[UI_MENU_ITEM_COUNT] = {
    UI_ICON_BOOK, UI_ICON_BOOK_STACK, UI_ICON_FLASHCARDS, UI_ICON_SEARCH,
};

/*
 * Highlighted tile: black fill, black outer border, white inner border and a
 * white icon. Other tiles: white fill, thin black outline, black icon.
 */
static void tile_create(lv_obj_t *screen, ui_icon_t icon,
                        int32_t x, int32_t y, int32_t size, bool selected)
{
    lv_obj_t *tile = ui_box(screen, size, size,
                            selected ? UI_BLACK : UI_WHITE, UI_BLACK, 2, 8);
    lv_obj_t *glyph;

    lv_obj_set_pos(tile, x, y);

    if (selected) {
        lv_obj_t *ring = ui_box(tile, size - 12, size - 12,
                                UI_BLACK, UI_WHITE, 2, 6);
        lv_obj_center(ring);
    }

    glyph = ui_icon_create(tile, icon, selected ? UI_WHITE : UI_BLACK);
    lv_obj_center(glyph);
}

void ui_show_menu(uint8_t selected_item, uint8_t battery_percent)
{
    lv_obj_t *screen;
    lv_obj_t *battery;
    char text[5];                       /* "100%" + NUL */
    const int32_t w = ui_width();
    const int32_t h = ui_height();
    const int32_t tile = (h * 2) / 3;
    const int32_t gap = (w - (int32_t)MENU_PAGE_SIZE * tile) / 3;
    const int32_t y = ((h - tile) / 2) + 4;     /* leave room for battery */
    unsigned int first;
    unsigned int i;

    if (selected_item >= UI_MENU_ITEM_COUNT) {
        selected_item = UI_MENU_ITEM_COUNT - 1U;
    }
    if (battery_percent > 100U) {
        battery_percent = 100U;
    }

    /* Page flips when the highlight crosses to the other pair. */
    first = ((unsigned int)selected_item / MENU_PAGE_SIZE) * MENU_PAGE_SIZE;

    screen = ui_screen_create();

    (void)snprintf(text, sizeof(text), "%u%%", battery_percent);
    battery = ui_label(screen, text, ui_font_small());
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -UI_MARGIN, 3);

    for (i = 0U; i < MENU_PAGE_SIZE; i++) {
        tile_create(screen, menu_icons[first + i],
                    gap + (int32_t)i * (tile + gap), y, tile,
                    (first + i) == selected_item);
    }

    ui_screen_present(screen);
}
