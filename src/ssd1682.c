/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Native Zephyr Display API driver for the Heltec Wireless Paper V1.2.
 * Panel: HT_E0213A367-BW, SSD1682, 122 x 250 visible pixels.
 * Controller RAM: 128 x 250 pixels (16 bytes per row).
 *
 * The controller sequence and polarity are ported from the user's supplied
 * ESPHome driver source. Full refresh and full-frame differential refresh are
 * supported, using the SSD1682 previous-image RAM bank.
 */

#define DT_DRV_COMPAT heltec_ssd1682

#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(ssd1682, CONFIG_LOG_DEFAULT_LEVEL);

#define SSD1682_WIDTH              122U
#define SSD1682_HEIGHT             250U
#define SSD1682_RAM_WIDTH          128U
#define SSD1682_STRIDE             (SSD1682_RAM_WIDTH / 8U)
#define SSD1682_FRAMEBUFFER_SIZE   (SSD1682_STRIDE * SSD1682_HEIGHT)
#define SSD1682_SPI_CHUNK_SIZE     1024U

#define SSD1682_CMD_DRIVER_OUTPUT  0x01U
#define SSD1682_CMD_SW_RESET       0x12U
#define SSD1682_CMD_DATA_ENTRY     0x11U
#define SSD1682_CMD_RAM_X_WINDOW   0x44U
#define SSD1682_CMD_RAM_Y_WINDOW   0x45U
#define SSD1682_CMD_TEMP_SENSOR    0x18U
#define SSD1682_CMD_RAM_X_POINTER  0x4EU
#define SSD1682_CMD_RAM_Y_POINTER  0x4FU
#define SSD1682_CMD_WAVEFORM       0x37U
#define SSD1682_CMD_BORDER         0x3CU
#define SSD1682_CMD_WRITE_BW_RAM   0x24U
#define SSD1682_CMD_WRITE_OLD_RAM  0x26U
#define SSD1682_CMD_UPDATE_CTRL   0x22U
#define SSD1682_CMD_MASTER_ACT    0x20U

struct ssd1682_config {
    struct spi_dt_spec spi;
    struct gpio_dt_spec dc;
    struct gpio_dt_spec reset;
    struct gpio_dt_spec busy;
    struct gpio_dt_spec power;
    uint32_t full_update_every;
    uint8_t border_full;
    uint8_t border_fast;
};

struct ssd1682_data {
    uint8_t framebuffer[SSD1682_FRAMEBUFFER_SIZE];
    uint32_t update_count;
};

static int ssd1682_spi_write(const struct device *dev, const uint8_t *buf,
                             size_t len)
{
    const struct ssd1682_config *cfg = dev->config;
    struct spi_buf tx_buf = {
        .buf = (void *)buf,
        .len = len,
    };
    const struct spi_buf_set tx_set = {
        .buffers = &tx_buf,
        .count = 1,
    };

    return spi_write_dt(&cfg->spi, &tx_set);
}

static int ssd1682_command(const struct device *dev, uint8_t command)
{
    const struct ssd1682_config *cfg = dev->config;
    int ret = gpio_pin_set_dt(&cfg->dc, 0);

    if (ret < 0) {
        return ret;
    }

    return ssd1682_spi_write(dev, &command, sizeof(command));
}

static int ssd1682_data_byte(const struct device *dev, uint8_t value)
{
    const struct ssd1682_config *cfg = dev->config;
    int ret = gpio_pin_set_dt(&cfg->dc, 1);

    if (ret < 0) {
        return ret;
    }

    return ssd1682_spi_write(dev, &value, sizeof(value));
}

static int ssd1682_data_array(const struct device *dev,
                              const uint8_t *data, size_t len)
{
    const struct ssd1682_config *cfg = dev->config;
    size_t offset;
    int ret = gpio_pin_set_dt(&cfg->dc, 1);

    if (ret < 0) {
        return ret;
    }

    /* Keep transfers bounded; each chunk is a separate SPI transaction. */
    for (offset = 0; offset < len; offset += SSD1682_SPI_CHUNK_SIZE) {
        size_t chunk = MIN(len - offset, SSD1682_SPI_CHUNK_SIZE);

        ret = ssd1682_spi_write(dev, data + offset, chunk);
        if (ret < 0) {
            return ret;
        }

        k_yield();
    }

    return 0;
}

/* BUSY is active HIGH on the SSD1682 panel. A very short operation may
 * finish before the first sample; that is normal and is not an error.
 */
static int ssd1682_wait_busy(const struct device *dev, uint32_t timeout_ms,
                             const char *operation)
{
    const struct ssd1682_config *cfg = dev->config;
    int busy = 0;
    int64_t start = k_uptime_get();

    while ((k_uptime_get() - start) < 100) {
        busy = gpio_pin_get_dt(&cfg->busy);
        if (busy < 0) {
            return busy;
        }
        if (busy > 0) {
            break;
        }
        k_msleep(1);
    }

    if (busy <= 0) {
        LOG_DBG("%s: no BUSY pulse observed", operation);
        return 0;
    }

    start = k_uptime_get();
    do {
        busy = gpio_pin_get_dt(&cfg->busy);
        if (busy < 0) {
            return busy;
        }
        if (busy == 0) {
            LOG_DBG("%s completed", operation);
            return 0;
        }
        k_msleep(10);
    } while ((k_uptime_get() - start) < timeout_ms);

    LOG_ERR("Timeout waiting for %s", operation);
    return -ETIMEDOUT;
}

static int ssd1682_hardware_reset(const struct device *dev)
{
    const struct ssd1682_config *cfg = dev->config;
    int ret;

    /* reset-gpios is active-low: logical 1 asserts reset. */
    ret = gpio_pin_set_dt(&cfg->reset, 1);
    if (ret < 0) {
        return ret;
    }
    k_msleep(10);

    ret = gpio_pin_set_dt(&cfg->reset, 0);
    if (ret < 0) {
        return ret;
    }
    k_msleep(20);

    return ssd1682_wait_busy(dev, 2000, "hardware reset");
}

static int ssd1682_set_ram_pointer(const struct device *dev)
{
    int ret;

    ret = ssd1682_command(dev, SSD1682_CMD_RAM_X_POINTER);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x00);
    if (ret < 0) return ret;

    ret = ssd1682_command(dev, SSD1682_CMD_RAM_Y_POINTER);
    if (ret < 0) return ret;
    return ssd1682_data_byte(dev, 0x00);
}

static int ssd1682_controller_init(const struct device *dev)
{
    int ret;

    ret = ssd1682_hardware_reset(dev);
    if (ret < 0) return ret;

    ret = ssd1682_command(dev, SSD1682_CMD_SW_RESET);
    if (ret < 0) return ret;
    k_msleep(10);
    ret = ssd1682_wait_busy(dev, 2000, "software reset");
    if (ret < 0) return ret;

    /* Driver output control: gates 0..249. SSD1682 takes two data bytes. */
    ret = ssd1682_command(dev, SSD1682_CMD_DRIVER_OUTPUT);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0xF9);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x00);
    if (ret < 0) return ret;

    /* X and Y increment mode. */
    ret = ssd1682_command(dev, SSD1682_CMD_DATA_ENTRY);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x03);
    if (ret < 0) return ret;

    /* X RAM window: byte columns 0..15 (128 controller pixels). */
    ret = ssd1682_command(dev, SSD1682_CMD_RAM_X_WINDOW);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x00);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x0F);
    if (ret < 0) return ret;

    /* SSD1682 uses single-byte Y coordinates in this register. */
    ret = ssd1682_command(dev, SSD1682_CMD_RAM_Y_WINDOW);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x00);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0xF9);
    if (ret < 0) return ret;

    /* Internal temperature sensor for OTP waveform selection. */
    ret = ssd1682_command(dev, SSD1682_CMD_TEMP_SENSOR);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x80);
    if (ret < 0) return ret;

    return ssd1682_set_ram_pointer(dev);
}

static int ssd1682_configure_waveform(const struct device *dev, bool fast)
{
    const struct ssd1682_config *cfg = dev->config;
    int ret;

    /* Panel-specific undocumented values from the working ESPHome source. */
    ret = ssd1682_command(dev, SSD1682_CMD_WAVEFORM);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x40);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x80);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x03);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, 0x0E);
    if (ret < 0) return ret;

    ret = ssd1682_command(dev, SSD1682_CMD_BORDER);
    if (ret < 0) return ret;
    return ssd1682_data_byte(dev, fast ? cfg->border_fast : cfg->border_full);
}

static int ssd1682_write_ram(const struct device *dev, uint8_t ram_command)
{
    const struct ssd1682_data *data = dev->data;
    int ret = ssd1682_set_ram_pointer(dev);

    if (ret < 0) return ret;
    ret = ssd1682_command(dev, ram_command);
    if (ret < 0) return ret;

    return ssd1682_data_array(dev, data->framebuffer,
                              sizeof(data->framebuffer));
}

static int ssd1682_refresh(const struct device *dev)
{
    const struct ssd1682_config *cfg = dev->config;
    struct ssd1682_data *data = dev->data;
    bool full = (data->update_count % cfg->full_update_every) == 0U;
    int ret;

    LOG_INF("%s refresh #%u", full ? "Full" : "Differential",
            data->update_count + 1U);

    /*
     * The supplied ESPHome implementation reinitializes before every full
     * refresh. Do not reset before a differential refresh: hardware reset
     * clears both image RAM banks and destroys the previous-image reference.
     */
    if (full) {
        ret = ssd1682_controller_init(dev);
        if (ret < 0) return ret;
    }

    ret = ssd1682_configure_waveform(dev, !full);
    if (ret < 0) return ret;

    /* Write the new image to RAM bank 0x24. */
    ret = ssd1682_write_ram(dev, SSD1682_CMD_WRITE_BW_RAM);
    if (ret < 0) return ret;

    if (full) {
        /*
         * A full refresh establishes a known reference image in both RAM
         * banks. Subsequent differential refreshes compare 0x24 against 0x26.
         */
        ret = ssd1682_write_ram(dev, SSD1682_CMD_WRITE_OLD_RAM);
        if (ret < 0) return ret;
    }

    ret = ssd1682_command(dev, SSD1682_CMD_UPDATE_CTRL);
    if (ret < 0) return ret;
    ret = ssd1682_data_byte(dev, full ? 0xF7 : 0xFF);
    if (ret < 0) return ret;

    ret = ssd1682_command(dev, SSD1682_CMD_MASTER_ACT);
    if (ret < 0) return ret;

    ret = ssd1682_wait_busy(dev, full ? 30000U : 10000U,
                            full ? "full display refresh" : "differential display refresh");
    if (ret < 0) return ret;

    if (!full) {
        /* The displayed image is now the new reference for the next update. */
        ret = ssd1682_write_ram(dev, SSD1682_CMD_WRITE_OLD_RAM);
        if (ret < 0) return ret;
    }

    data->update_count++;
    return 0;
}

static int ssd1682_write(const struct device *dev, uint16_t x, uint16_t y,
                         const struct display_buffer_descriptor *desc,
                         const void *buf)
{
    struct ssd1682_data *data = dev->data;
    const uint8_t *src = buf;
    size_t src_stride;
    uint16_t row;
    uint16_t col;

    if ((buf == NULL) || (desc == NULL) || (desc->width == 0U) ||
        (desc->height == 0U) || (desc->pitch < desc->width)) {
        return -EINVAL;
    }

    /* This driver accepts Zephyr MONO01: set bits represent white pixels. */
    src_stride = DIV_ROUND_UP(desc->pitch, 8U);
    if (desc->buf_size < (src_stride * desc->height)) {
        return -EINVAL;
    }

    if ((x >= SSD1682_WIDTH) || (y >= SSD1682_HEIGHT)) {
        return -EINVAL;
    }

    for (row = 0; row < desc->height && (y + row) < SSD1682_HEIGHT; row++) {
        const uint8_t *src_row = src + (row * src_stride);

        for (col = 0; col < desc->width && (x + col) < SSD1682_WIDTH; col++) {
            uint16_t dst_x = x + col;
            uint16_t dst_y = y + row;
            size_t dst_index = (dst_y * SSD1682_STRIDE) + (dst_x / 8U);
            uint8_t dst_mask = (uint8_t)(0x80U >> (dst_x & 7U));
            bool is_white = (src_row[col / 8U] & (0x80U >> (col & 7U))) != 0U;

            if (is_white) {
                data->framebuffer[dst_index] |= dst_mask;
            } else {
                data->framebuffer[dst_index] &= (uint8_t)~dst_mask;
            }
        }
    }

    /* LVGL may send multiple dirty rectangles. Refresh only after the last. */
    if (!desc->frame_incomplete) {
        int ret = ssd1682_refresh(dev);
        if (ret < 0) {
            LOG_ERR("Full refresh failed: %d", ret);
            return ret;
        }
    }

    return 0;
}

static int ssd1682_blanking_on(const struct device *dev)
{
    ARG_UNUSED(dev);
    /* E-paper retains its last image; blanking is intentionally a no-op. */
    return 0;
}

static int ssd1682_blanking_off(const struct device *dev)
{
    ARG_UNUSED(dev);
    return 0;
}

static void ssd1682_get_capabilities(const struct device *dev,
                                     struct display_capabilities *capabilities)
{
    ARG_UNUSED(dev);

    memset(capabilities, 0, sizeof(*capabilities));
    capabilities->x_resolution = SSD1682_WIDTH;
    capabilities->y_resolution = SSD1682_HEIGHT;
    capabilities->supported_pixel_formats = PIXEL_FORMAT_MONO01;
    capabilities->current_pixel_format = PIXEL_FORMAT_MONO01;
    capabilities->screen_info = SCREEN_INFO_MONO_MSB_FIRST | SCREEN_INFO_EPD;
}

static const struct display_driver_api ssd1682_api = {
    .blanking_on = ssd1682_blanking_on,
    .blanking_off = ssd1682_blanking_off,
    .write = ssd1682_write,
    .get_capabilities = ssd1682_get_capabilities,
};

static int ssd1682_init(const struct device *dev)
{
    const struct ssd1682_config *cfg = dev->config;
    struct ssd1682_data *data = dev->data;
    int ret;

    if (cfg->full_update_every == 0U) {
        LOG_ERR("full-update-every must be greater than zero");
        return -EINVAL;
    }

    if (!spi_is_ready_dt(&cfg->spi)) {
        LOG_ERR("SPI bus is not ready");
        return -ENODEV;
    }

    if (!gpio_is_ready_dt(&cfg->dc) || !gpio_is_ready_dt(&cfg->reset) ||
        !gpio_is_ready_dt(&cfg->busy) || !gpio_is_ready_dt(&cfg->power)) {
        LOG_ERR("One or more display GPIO controllers are not ready");
        return -ENODEV;
    }

    ret = gpio_pin_configure_dt(&cfg->power, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;
    ret = gpio_pin_set_dt(&cfg->power, 1); /* Active-low VEXT enable. */
    if (ret < 0) return ret;
    k_msleep(10);

    ret = gpio_pin_configure_dt(&cfg->dc, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;
    ret = gpio_pin_configure_dt(&cfg->reset, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;
    ret = gpio_pin_configure_dt(&cfg->busy, GPIO_INPUT);
    if (ret < 0) return ret;

    memset(data->framebuffer, 0xFF, sizeof(data->framebuffer));

    ret = ssd1682_controller_init(dev);
    if (ret < 0) {
        LOG_ERR("Controller initialization failed: %d", ret);
        return ret;
    }

    LOG_INF("SSD1682 initialized (%u x %u visible, %u-byte RAM)",
            SSD1682_WIDTH, SSD1682_HEIGHT, SSD1682_FRAMEBUFFER_SIZE);
    return 0;
}

#define SSD1682_DEFINE(inst)                                                   \
    static struct ssd1682_data ssd1682_data_##inst;                            \
    static const struct ssd1682_config ssd1682_config_##inst = {                \
        .spi = SPI_DT_SPEC_INST_GET(inst,                                      \
                SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB, 0),            \
        .dc = GPIO_DT_SPEC_INST_GET(inst, dc_gpios),                            \
        .reset = GPIO_DT_SPEC_INST_GET(inst, reset_gpios),                      \
        .busy = GPIO_DT_SPEC_INST_GET(inst, busy_gpios),                        \
        .power = GPIO_DT_SPEC_INST_GET(inst, power_gpios),                      \
        .full_update_every = DT_INST_PROP_OR(inst, full_update_every, 15),     \
        .border_full = DT_INST_PROP_OR(inst, border_full, 0x01),               \
        .border_fast = DT_INST_PROP_OR(inst, border_fast, 0x81),                \
    };                                                                          \
    DEVICE_DT_INST_DEFINE(inst, ssd1682_init, NULL,                            \
                          &ssd1682_data_##inst, &ssd1682_config_##inst,         \
                          POST_KERNEL, 80, &ssd1682_api);

DT_INST_FOREACH_STATUS_OKAY(SSD1682_DEFINE)
