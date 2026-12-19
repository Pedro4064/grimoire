#ifndef _UI_DISPLAY_H_
#define _UI_DISPLAY_H_

#include <lvgl.h>
#include <zephyr/kernel.h>

void ui_display_set_device(const struct device *screen_device);
lv_display_t *ui_display_create();
#endif