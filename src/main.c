/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <lvgl.h>

#include "ui/ui.h"

/*
 * Heltec Wireless Paper V1.2 / E0213A367-BW:
 * native panel geometry is 122 x 250 (portrait).
 */
#define DISPLAY_WIDTH       122U
#define DISPLAY_HEIGHT      250U
#define LVGL_BUFFER_LINES   16U
#define DEMO_SCREEN_MS      4000U
#define DEMO_SCREEN_COUNT   15U

static const struct device *epd = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

#define PANEL_WIDTH         122U
#define PANEL_HEIGHT        250U
#define LVGL_WIDTH          250U
#define LVGL_HEIGHT         122U

#define LVGL_BUFFER_LINES   16U

static uint8_t lvgl_draw_buffer[
    LVGL_WIDTH * LVGL_BUFFER_LINES
] __aligned(4);


#define ROTATED_BUFFER_SIZE (LVGL_WIDTH * LVGL_BUFFER_LINES)

#define MONO_BUFFER_SIZE \
    (((LVGL_BUFFER_LINES + 7U) / 8U) * PANEL_HEIGHT)

static uint8_t rotated_buffer[ROTATED_BUFFER_SIZE] __aligned(4);
static uint8_t mono_flush_buffer[MONO_BUFFER_SIZE] __aligned(4);

static void display_flush(lv_display_t *display,
                          const lv_area_t *area,
                          uint8_t *px_map)
{
    lv_area_t rotated_area = *area;

    lv_display_rotation_t rotation =
        lv_display_get_rotation(display);

    int32_t src_w = lv_area_get_width(area);
    int32_t src_h = lv_area_get_height(area);

    const uint8_t *pixels = px_map;

    int32_t out_w = src_w;
    int32_t out_h = src_h;

    if (rotation != LV_DISPLAY_ROTATION_0) {

        lv_display_rotate_area(display, &rotated_area);

        out_w = lv_area_get_width(&rotated_area);
        out_h = lv_area_get_height(&rotated_area);

        lv_draw_sw_rotate(
            px_map,
            rotated_buffer,
            src_w,
            src_h,
            src_w,
            out_w,
            rotation,
            lv_display_get_color_format(display)
        );
        pixels = rotated_buffer;
    }

    size_t row_bytes = (out_w + 7) / 8;
    size_t buffer_size = row_bytes * out_h;

    if (buffer_size > sizeof(mono_flush_buffer)) {
        printk("Flush buffer overflow\n");
        lv_display_flush_ready(display);
        return;
    }

    struct display_buffer_descriptor desc = {
        .buf_size = buffer_size,
        .width = out_w,
        .height = out_h,
        .pitch = out_w,
        .frame_incomplete = !lv_display_flush_is_last(display),
    };

    memset(mono_flush_buffer, 0, sizeof(mono_flush_buffer));

    for (int32_t y = 0; y < out_h; y++) {
        for (int32_t x = 0; x < out_w; x++) {

            uint8_t luminance = pixels[y * out_w + x];

            if (luminance >= 128U) {
                mono_flush_buffer[y * row_bytes + (x / 8)] |=
                    (uint8_t)(0x80U >> (x & 7));
            }
        }
    }

    int ret = display_write(
        epd,
        (uint16_t)rotated_area.x1,
        (uint16_t)rotated_area.y1,
        &desc,
        mono_flush_buffer
    );

    if (ret < 0) {
        printk("display_write failed: %d\n", ret);
    }

    lv_display_flush_ready(display);
}

/* Demo data is deliberately independent of presenter state/navigation. */
static void demo_show(unsigned int index)
{
    static const ui_book_entry_t books[] = {
        { "Call of Cthulhu", 15 },
        { "The Fellowship of the Ring", 30 },
        { "The Martian", 5 },
    };
    static const ui_group_entry_t groups[] = {
        { "Japanese Words" },
        { "Kanji" },
        { "Katakana" },
    };

    switch (index) {
    case 0:
        ui_show_menu(0, 85);
        break;
    case 1:
        ui_show_menu(1, 85);
        break;
    case 2:
        ui_show_menu(2, 85);
        break;
    case 3:
        ui_show_menu(3, 85);
        break;
    case 4:
        ui_show_book_reader(
            "O horror no barro. A coisa mais misericordiosa do mundo, "
            "penso eu, e a incapacidade da mente humana de correlacionar "
            "todo o seu conteudo. Vivemos em uma ilha.",
            35);
        break;
    case 5:
        ui_show_book_list(books, 3, 0);
        break;
    case 6:
        ui_show_book_list(books, 3, 1);
        break;
    case 7:
        ui_show_flashcard_group_list(groups, 3, 0);
        break;
    case 8:
        ui_show_flashcard_group_list(groups, 3, 1);
        break;
    case 9:
        ui_show_flashcard("みず");
        break;
    case 10:
        ui_show_flashcard("Water");
        break;
    case 11:
        ui_show_status(UI_STATUS_CONNECTING);
        break;
    case 12:
        ui_show_status(UI_STATUS_DOWNLOADING);
        break;
    case 13:
        ui_show_status(UI_STATUS_SUCCESS);
        break;
    case 14:
        ui_show_status(UI_STATUS_FAILURE);
        break;
    default:
        break;
    }
}

int main(void)
{
    lv_display_t *display;
    int ret;
    unsigned int demo_index = 0U;

    printk("Grimorio UI demo: Heltec Wireless Paper V1.2\n");
    printk("Native display geometry: %u x %u\n",
           DISPLAY_WIDTH, DISPLAY_HEIGHT);

    if (!device_is_ready(epd)) {
        printk("ERROR: e-paper device is not ready\n");
        return -ENODEV;
    }

    ret = display_blanking_off(epd);
    if (ret < 0) {
        printk("display_blanking_off failed: %d\n", ret);
        return ret;
    }

    lv_init();
    /* Without a tick source LVGL's timers (including the refresh timer) never
     * fire. Harmless if Zephyr's LVGL glue already installed one. */
    lv_tick_set_cb(k_uptime_get_32);

    display = lv_display_create(PANEL_WIDTH, PANEL_HEIGHT);

    lv_display_set_color_format(display, LV_COLOR_FORMAT_L8);

    /* Rotate logical UI 90 degrees clockwise. */
    lv_display_set_rotation(display, LV_DISPLAY_ROTATION_90);
    lv_display_set_flush_cb(display, display_flush);
    lv_display_set_buffers(
        display,
        lvgl_draw_buffer,
        NULL,
        sizeof(lvgl_draw_buffer),
        LV_DISPLAY_RENDER_MODE_PARTIAL
    );

    ret = ui_init(display);
    if (ret < 0) {
        printk("ui_init failed: %d\n", ret);
        return ret;
    }

    /*
     * One screen at a time: build it, force a synchronous refresh (this blocks
     * until the e-paper flush is done, so the hold time below starts after the
     * panel has actually changed), then hold it.
     */
    while (1) {
        demo_show(demo_index);
        lv_refr_now(display);
        k_msleep(DEMO_SCREEN_MS);
        demo_index = (demo_index + 1U) % DEMO_SCREEN_COUNT;
    }

    return 0;
}
