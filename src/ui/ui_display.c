#include <stdint.h>
#include <lvgl.h>

#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

/*
 * Heltec Wireless Paper V1.2 / E0213A367-BW:
 * native panel geometry is 122 x 250 (portrait).
 */
#define DISPLAY_WIDTH       122U
#define DISPLAY_HEIGHT      250U
#define LVGL_BUFFER_LINES   16U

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

static const struct device *epd;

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

void ui_display_set_device(const struct device *screen_device)
{
    epd = screen_device;
}

lv_display_t *ui_display_create()
{

    lv_display_t *display;
    lv_init();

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

    return display;
}