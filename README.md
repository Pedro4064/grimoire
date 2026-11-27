# Heltec Wireless Paper V1.2 — Zephyr + LVGL + SSD1682

This project is a first native Zephyr Display API driver for the Heltec
Wireless Paper V1.2 panel (HT_E0213A367-BW / SSD1682), plus an LVGL 9
`Hello World!` application.

## Hardware assumptions

- Heltec Wireless Paper V1.2, ESP32-S3
- Panel visible resolution: 122 x 250 (portrait)
- Controller RAM: 128 x 250, 16 bytes per row, 4,000 bytes total
- SPI: mode 0, MSB first, 4 MHz
- MOSI GPIO2, SCLK GPIO3, CS GPIO4
- DC GPIO5, RESET GPIO6 (active low), BUSY GPIO7 (active high)
- VEXT enable GPIO45 (active low; represented as `&gpio1 13` in this ESP32-S3
  Zephyr devicetree)
- UART0 console at 115200 baud (GPIO43 TX / GPIO44 RX as routed by the board)

The driver uses the controller initialization and full-refresh sequence from
the ESPHome source supplied with this conversation. It supports full refresh and full-frame differential (fast) refresh. The first
refresh is full; the default is one full refresh every 15 updates, with the
intervening updates using the SSD1682 differential waveform. This follows
the supplied ESPHome implementation.

## Build

From an initialized Zephyr workspace with the ESP32-S3 board support and LVGL
module available:

```sh
west build -p always \
  -b esp32s3_devkitc/esp32s3/procpu \
  /path/to/heltec_wireless_paper_lvgl
```

Flash:

```sh
west flash
```

Serial monitor (if using the Espressif west extension):

```sh
west espressif monitor
```

Alternatively, use your usual serial terminal on the board's UART0/CP2102 port
at 115200 baud, 8-N-1.

## Notes / first test

1. Confirm that the board is actually V1.2. Earlier revisions use a different
   e-paper controller and must not use this driver.
2. This project uses a generic ESP32-S3 DevKitC board target and an application
   overlay. It is not a dedicated Heltec board definition.
3. The app manually initializes LVGL and uses an 8-bit luminance draw buffer.
   Its flush callback packs pixels into Zephyr MONO01 and sends partial regions
   to the native display driver. The SSD1682 driver accumulates those regions
   and performs one full panel refresh at the end of each LVGL frame.
4. E-paper refresh is slow by design. Full refresh allows up to 30 s for BUSY;
   differential refresh allows up to 10 s. The counter demo updates every 5 s.
5. Differential refresh still transfers the complete 4,000-byte framebuffer;
   it is not yet a rectangular partial-window update. It uses the previous-image
   RAM bank (0x26) as the reference and synchronizes that bank after each fast
   refresh. The refresh counter uses `full-update-every = <15>` by default: refresh #1 is full, refreshes #2–#15 are differential, and refresh #16 is full again.
6. The driver has not been built against your local Zephyr checkout in this
   environment. Treat this as an initial implementation to compile and test;
   API/Kconfig differences in the exact Zephyr 4.3 manifest may require small
   adjustments. In particular, check the LVGL module version and ESP32-S3
   pinctrl macro availability if devicetree compilation reports an error.
