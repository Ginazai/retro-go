# esp32-32e-4.0-touch

Target for the LCD Wiki [4.0inch ESP32-32E Display](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display)
(SKUs E32R40T/E32N40T - you need the touch version, E32R40T).

- MCU: ESP32-32E (classic ESP32-D0WD-V3, 4MB flash)
- Screen: 320x480 ST7796, 4-wire SPI, driven landscape (480x320)
- Touch: XPT2046 resistive controller, SPI (shares the LCD bus, own CS pin)
- Storage: microSD over its own independent SPI bus

## !! No PSRAM !!

The "ESP32-32E" module on this board is a WROOM-class module, which per Espressif's
naming/datasheets does not include PSRAM (that's what the WROVER modules are for), and
the LCD Wiki spec sheet doesn't list any either. Retro-Go generally expects PSRAM to be
available. `CONFIG_SPIRAM_IGNORE_NOTFOUND` is enabled in this target's `sdkconfig` so
the firmware will still boot without it, but with only ~320KB of internal RAM you should
expect to be limited to the lighter cores (NES, Game Boy/Color, etc.) and possibly reduced
buffering/performance elsewhere. If your specific board revision does have PSRAM, nothing
else needs to change.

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

## Things you will need to tune

- `RG_TOUCH_CAL_X0/X1/Y0/Y1` in `config.h` - these are typical starting values for a
  resistive XPT2046 panel, not a calibration for your specific unit. If touches feel
  offset or clipped near the edges, adjust these against the panel's actual raw range.
- `RG_TOUCH_SWAP_XY` / `RG_TOUCH_INVERT_X` / `RG_TOUCH_INVERT_Y` if touch input doesn't
  line up with what's on screen.
- `RG_BATTERY_CALC_PERCENT`/`RG_BATTERY_CALC_VOLTAGE` - the board's voltage divider ratio
  isn't documented, verify against a multimeter.
