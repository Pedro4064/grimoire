/* SPDX-License-Identifier: Apache-2.0 */

#include "zephyr/sleep.h"
#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/logging/log_ctrl.h>

LOG_MODULE_REGISTER(APP, LOG_LEVEL_DBG);

#include <lvgl.h>

#include "ui/ui.h"
#include "ui/ui_display.h"
#include "presenter/presenter.h"

#define DEMO_SCREEN_MS      4000U
#define DEMO_SCREEN_COUNT   15U

#define STACK_SIZE 8192
#define PRIORITY 5 

static const struct device *epd = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>

static void tap_cb(struct input_event *evt, void *user_data)
{
	if (!evt->sync) {
		return;
	}

    if (evt->value != 1)
        return;

    struct presenter_event_msg event = {0};
	if (evt->code == INPUT_KEY_4) {
        LOG_ERR("Double tap detected");
        event.data.btn = PRESENTER_BUTTON_BACK;
	} else if (evt->code == INPUT_KEY_2) {
		LOG_ERR("Single tap detected");
        event.data.btn = PRESENTER_BUTTON_NEXT;
	}else if (evt->code == INPUT_KEY_3) {
		LOG_ERR("Long tap detected");
        event.data.btn = PRESENTER_BUTTON_SELECT;
	}else {
        return;
    }


    // TODO: better handling of await timeout
    k_msgq_put(&presenter_event_msg_q, &event, K_MSEC(1000));
}

INPUT_CALLBACK_DEFINE(NULL, tap_cb, NULL);
K_THREAD_DEFINE(
    presenter_id,
    STACK_SIZE,
    presenter_task,
    NULL, NULL, NULL,
    PRIORITY,
    0,
    -1
);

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
    int ret;
    lv_display_t *display; 
    // unsigned int demo_index = 0U;

    LOG_INF("Grimorio UI demo: Heltec Wireless Paper V1.2\n");

    if (!device_is_ready(epd)) {
        LOG_INF("ERROR: e-paper device is not ready\n");
        return -ENODEV;
    }
    else if (display_blanking_off(epd) < 0) {
        LOG_INF("display_blanking_off failed\n");
        return 0;
    }

    

    ui_display_set_device(epd);
    display = ui_display_create();
    ret = ui_init(display);
    if (ret < 0) {
        LOG_INF("ui_init failed: %d\n", ret);
        return ret;
    }
    presenter_init();

    /*
     * One screen at a time: build it, force a synchronous refresh (this blocks
     * until the e-paper flush is done, so the hold time below starts after the
     * panel has actually changed), then hold it.
     */
    // while (1) {
    //     demo_show(demo_index);
    //     lv_refr_now(display);
    //     k_msleep(DEMO_SCREEN_MS);
    //     demo_index = (demo_index + 1U) % DEMO_SCREEN_COUNT;
    // }
    k_thread_start(presenter_id);
    while (1) {
        LOG_INF("Periodical wakup");
        k_msleep(1000);
    }

    return 0;
}
