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

#define DISPLAY_WIDTH       122U
#define DISPLAY_HEIGHT      250U
#define LVGL_BUFFER_LINES   16U
#define MONO_ROW_BYTES     ((DISPLAY_WIDTH + 7U) / 8U)
#define MONO_BUFFER_SIZE   (MONO_ROW_BYTES * LVGL_BUFFER_LINES)

static const struct device *epd = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

/* LVGL renders an 8-bit luminance buffer; the flush callback packs it into
 * Zephyr MONO01 (1=white, 0=black) before passing it to the display driver.
 */
static uint8_t lvgl_draw_buffer[DISPLAY_WIDTH * LVGL_BUFFER_LINES] __aligned(4);
static uint8_t mono_flush_buffer[MONO_BUFFER_SIZE] __aligned(4);

static void display_flush(lv_display_t *display, const lv_area_t *area,
                          uint8_t *px_map)
{
    int32_t width = area->x2 - area->x1 + 1;
    int32_t height = area->y2 - area->y1 + 1;
    size_t row_bytes = (size_t)((width + 7) / 8);
    struct display_buffer_descriptor desc = {
        .buf_size = (uint32_t)(row_bytes * (size_t)height),
        .width = (uint16_t)width,
        .height = (uint16_t)height,
        .pitch = (uint16_t)width,
        .frame_incomplete = !lv_display_flush_is_last(display),
    };
    int32_t row;
    int32_t col;
    int ret;

    memset(mono_flush_buffer, 0x00, sizeof(mono_flush_buffer));

    for (row = 0; row < height; row++) {
        for (col = 0; col < width; col++) {
            uint8_t luminance = px_map[(row * width) + col];

            /* A set bit is white in Zephyr's MONO01 format. */
            if (luminance >= 128U) {
                mono_flush_buffer[(row * row_bytes) + (col / 8)] |=
                    (uint8_t)(0x80U >> (col & 7));
            }
        }
    }

    ret = display_write(epd, (uint16_t)area->x1, (uint16_t)area->y1,
                        &desc, mono_flush_buffer);
    if (ret < 0) {
        printk("SSD1682 display_write failed: %d\n", ret);
    }

    lv_display_flush_ready(display);
}


static void counter_timer_cb(lv_timer_t *timer)
{
    lv_obj_t *label = lv_timer_get_user_data(timer);
    uint32_t uptime = k_uptime_get_32() / 1000U;

    lv_label_set_text_fmt(label, "Hello World!\n\nUptime: %u s", uptime);
    printk("LVGL uptime: %u seconds\n", uptime);
}

int main(void)
{
    lv_display_t *display;
    lv_obj_t *screen;
    lv_obj_t *label;
    int ret;

    printk("Heltec Wireless Paper V1.2 / Zephyr + LVGL\n");
    printk("Display: %s\n", epd->name);

    if (!device_is_ready(epd)) {
        printk("ERROR: SSD1682 display device is not ready\n");
        return -ENODEV;
    }

    ret = display_blanking_off(epd);
    if (ret < 0) {
        printk("display_blanking_off failed: %d\n", ret);
        return ret;
    }

    lv_init();

    display = lv_display_create(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    if (display == NULL) {
        printk("ERROR: lv_display_create failed\n");
        return -ENOMEM;
    }

    lv_display_set_color_format(display, LV_COLOR_FORMAT_L8);
    lv_display_set_flush_cb(display, display_flush);
    lv_display_set_buffers(display, lvgl_draw_buffer, NULL,
                           sizeof(lvgl_draw_buffer),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);

    screen = lv_display_get_screen_active(display);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    label = lv_label_create(screen);
    lv_label_set_text(label, "Hello World!\n\nUptime: 0 s");
    lv_obj_set_style_text_color(label, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);

    /* Each text change triggers an LVGL flush and an e-paper refresh. */
    lv_timer_create(counter_timer_cb, 5000, label);

    printk("LVGL initialized; counter updates every 5 seconds\n");

    while (1) {
        lv_tick_inc(5);
        (void)lv_timer_handler();
        k_msleep(5);
    }

    return 0;
}
