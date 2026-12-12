/* SPDX-License-Identifier: Apache-2.0 */
#include "ui_internal.h"

/*
 * Icons are built from a few LVGL primitives on a UI_ICON_SIZE (40x40) grid:
 * poly-lines, rings and arcs. Polyline point arrays must outlive the lv_line
 * that uses them, hence `static const`.
 */

#define STROKE   3
#define POINTS(a) (a), (uint32_t)(sizeof(a) / sizeof((a)[0]))

/* "Book": a folded map, as in the design. */
static const lv_point_precise_t book_outline[] = {
    {4, 6}, {15, 2}, {25, 6}, {36, 2}, {36, 32},
    {25, 36}, {15, 32}, {4, 36}, {4, 6},
};
static const lv_point_precise_t book_fold_a[] = { {15, 2}, {15, 32} };
static const lv_point_precise_t book_fold_b[] = { {25, 6}, {25, 36} };

/* "Book pile": four stacked bars. */
static const lv_point_precise_t pile_1[] = { {4, 8},  {36, 8}  };
static const lv_point_precise_t pile_2[] = { {4, 16}, {36, 16} };
static const lv_point_precise_t pile_3[] = { {4, 24}, {36, 24} };
static const lv_point_precise_t pile_4[] = { {4, 32}, {36, 32} };

/* "Flash cards": a front card and the visible edges of the one behind it. */
static const lv_point_precise_t card_front[] = {
    {4, 12}, {30, 12}, {30, 36}, {4, 36}, {4, 12},
};
static const lv_point_precise_t card_back[] = {
    {12, 12}, {12, 4}, {38, 4}, {38, 28}, {30, 28},
};

static const lv_point_precise_t search_handle[] = { {25, 25}, {36, 36} };

static const lv_point_precise_t download_tray[] = {
    {5, 20}, {5, 35}, {35, 35}, {35, 20},
};
static const lv_point_precise_t download_shaft[] = { {20, 3}, {20, 27} };
static const lv_point_precise_t download_head[]  = { {11, 18}, {20, 27}, {29, 18} };

static const lv_point_precise_t check_mark[] = { {5, 21}, {15, 31}, {35, 8} };

static const lv_point_precise_t cross_a[] = { {7, 7},  {33, 33} };
static const lv_point_precise_t cross_b[] = { {33, 7}, {7, 33}  };

static void poly(lv_obj_t *parent, const lv_point_precise_t *pts, uint32_t n,
                 int32_t width, lv_color_t color)
{
    lv_obj_t *line = lv_line_create(parent);

    lv_obj_remove_style_all(line);
    lv_line_set_points(line, pts, n);
    lv_obj_set_pos(line, 0, 0);
    lv_obj_set_style_line_width(line, width, LV_PART_MAIN);
    lv_obj_set_style_line_color(line, color, LV_PART_MAIN);
    lv_obj_set_style_line_rounded(line, true, LV_PART_MAIN);
}

/* Circle outline (fill == false) or solid dot (fill == true). */
static void circle(lv_obj_t *parent, int32_t x, int32_t y, int32_t diameter,
                   int32_t border, bool fill, lv_color_t color)
{
    lv_obj_t *c = lv_obj_create(parent);

    lv_obj_remove_style_all(c);
    lv_obj_set_pos(c, x, y);
    lv_obj_set_size(c, diameter, diameter);
    lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(c, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(c, fill ? LV_OPA_COVER : LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_color(c, color, LV_PART_MAIN);
    lv_obj_set_style_border_width(c, fill ? 0 : border, LV_PART_MAIN);
}

/* The top 90 degrees of a ring centered on (cx, cy). */
static void wifi_arc(lv_obj_t *parent, int32_t cx, int32_t cy,
                     int32_t outer_radius, int32_t width, lv_color_t color)
{
    lv_obj_t *arc = lv_arc_create(parent);

    lv_obj_remove_style_all(arc);
    lv_obj_set_size(arc, 2 * outer_radius, 2 * outer_radius);
    lv_obj_set_pos(arc, cx - outer_radius, cy - outer_radius);
    lv_arc_set_rotation(arc, 0);
    lv_arc_set_bg_angles(arc, 225, 315);
    lv_obj_set_style_arc_width(arc, width, LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, color, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, false, LV_PART_MAIN);
}

lv_obj_t *ui_icon_create(lv_obj_t *parent, ui_icon_t icon, lv_color_t c)
{
    lv_obj_t *root = lv_obj_create(parent);

    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, UI_ICON_SIZE, UI_ICON_SIZE);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);

    switch (icon) {
    case UI_ICON_BOOK:
        poly(root, POINTS(book_outline), STROKE, c);
        poly(root, POINTS(book_fold_a), STROKE, c);
        poly(root, POINTS(book_fold_b), STROKE, c);
        break;

    case UI_ICON_BOOK_STACK:
        poly(root, POINTS(pile_1), 4, c);
        poly(root, POINTS(pile_2), 4, c);
        poly(root, POINTS(pile_3), 4, c);
        poly(root, POINTS(pile_4), 4, c);
        break;

    case UI_ICON_FLASHCARDS:
        poly(root, POINTS(card_back), STROKE, c);
        poly(root, POINTS(card_front), STROKE, c);
        break;

    case UI_ICON_SEARCH:
        circle(root, 3, 3, 26, STROKE, false, c);
        poly(root, POINTS(search_handle), 5, c);
        break;

    case UI_ICON_WIFI:
        wifi_arc(root, 20, 32, 26, 4, c);
        wifi_arc(root, 20, 32, 18, 4, c);
        wifi_arc(root, 20, 32, 10, 4, c);
        circle(root, 17, 29, 6, 0, true, c);
        break;

    case UI_ICON_DOWNLOAD:
        poly(root, POINTS(download_tray), STROKE, c);
        poly(root, POINTS(download_shaft), STROKE, c);
        poly(root, POINTS(download_head), STROKE, c);
        break;

    case UI_ICON_CHECK:
        poly(root, POINTS(check_mark), 4, c);
        break;

    case UI_ICON_CROSS:
        poly(root, POINTS(cross_a), 4, c);
        poly(root, POINTS(cross_b), 4, c);
        break;
    }

    return root;
}
