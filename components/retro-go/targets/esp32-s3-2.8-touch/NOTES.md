# esp32-s3-2.8-touch

Target for the LCD Wiki [2.8inch ESP32-S3 Display](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display)
(SKUs ES3C28P/ES3N28P - you need the touch version, ES3C28P).

- MCU: ESP32-S3 (N16R8: 16MB flash / 8MB PSRAM)
- Screen: 240x320 ILI9341V, 4-wire SPI, driven landscape (320x240)
- Touch: FT6336G capacitive controller, I2C
- Storage: microSD over native 1-bit SDIO (no SPI mode - the board doesn't expose a CS line)

## Controls

This board has no physical buttons besides BOOT/RESET, so it's set up as a touch-only
device. `RG_GAMEPAD_TOUCH_MAP` in `config.h` splits the screen into zones that behave
like the on-screen controls in a mobile game:

- Top bar: L, Select, Start, Menu, Option, R
- Bottom-left: D-Pad (cross layout)
- Bottom-right: A/B/X/Y (diamond layout)

The BOOT button (GPIO0) is also mapped to Menu as a physical backup.

There is no visible overlay drawn for these zones (retro-go doesn't have an on-screen
button HUD) - you'll want to memorize the layout, or adjust the rectangles in
`RG_GAMEPAD_TOUCH_MAP` to line up with a background image/border of your choosing.

## Things you may need to tune

- `RG_TOUCH_SWAP_XY` / `RG_TOUCH_INVERT_X` / `RG_TOUCH_INVERT_Y` in `config.h` if touch
  input doesn't line up with what's on screen.
- `RG_BATTERY_CALC_PERCENT`/`RG_BATTERY_CALC_VOLTAGE` - the board's voltage divider ratio
  isn't documented, verify against a multimeter.
- `RG_SCREEN_SPEED` can likely be pushed to `SPI_MASTER_FREQ_80M` once you've confirmed
  the display looks correct at 40MHz.
