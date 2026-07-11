// Target: LCD Wiki "4.0inch ESP32-32E Display" (E32R40T / E32N40T)
// https://www.lcdwiki.com/4.0inch_ESP32-32E_Display
//
// 320x480 TFT panel (ST7796) + XPT2046 resistive touch (SPI, shares the LCD bus),
// driven by an onboard classic ESP32-32E (ESP32-WROOM-32E). This board has no
// physical gamepad buttons, so it is set up as a touch-only device: the touchscreen
// is carved into on-screen zones that act like buttons, similar to the on-screen
// controls found in mobile games. The BOOT button (GPIO0) is also mapped as a
// physical MENU shortcut.
//
// !! IMPORTANT !!
// The ESP32-32E module used on this board is a WROOM-class module and, per its
// datasheet, does NOT include PSRAM (unlike WROVER modules). Retro-Go normally
// expects PSRAM to be present (see PORTING.md). CONFIG_SPIRAM_IGNORE_NOTFOUND is
// enabled in this target's sdkconfig so the firmware will still boot without it,
// but with only ~320KB of usable internal RAM you should expect to be limited to
// the lighter cores (eg NES, Game Boy/Color) and possibly reduced buffering/speed.
// If your particular board revision does have PSRAM, no changes are required.
//
// NOTE: touch zone coordinates below assume the default RG_SCREEN_ROTATE/RG_TOUCH_*
// values in this file, and the XPT2046 calibration constants (RG_TOUCH_CAL_*) are
// typical starting points, not a per-unit calibration -- expect to tune them.

// Target definition
#define RG_TARGET_NAME               "ESP32-32E-4.0-TOUCH"

// Storage (SD card SPI bus is independent from the LCD/touch SPI bus)
#define RG_STORAGE_ROOT               "/sd"
#define RG_STORAGE_SDSPI_HOST         SPI3_HOST
#define RG_STORAGE_SDSPI_SPEED        SDMMC_FREQ_DEFAULT
// #define RG_STORAGE_SDMMC_HOST       SDMMC_HOST_SLOT_1
// #define RG_STORAGE_SDMMC_SPEED      SDMMC_FREQ_DEFAULT
// #define RG_STORAGE_FLASH_PARTITION  "vfs"

// Audio (onboard mono amplifier fed by the ESP32's internal DAC on GPIO26)
#define RG_AUDIO_USE_INT_DAC          2   // 0 = Disable, 1 = GPIO25, 2 = GPIO26, 3 = Both
#define RG_AUDIO_USE_EXT_DAC          0   // 0 = Disable, 1 = Enable

// Video
#define RG_SCREEN_DRIVER              0   // 0 = ILI9341/ST7789 (ST7796 uses the same command set)
#define RG_SCREEN_HOST                 SPI2_HOST
#define RG_SCREEN_SPEED                 SPI_MASTER_FREQ_40M
#define RG_SCREEN_BACKLIGHT             1
#define RG_SCREEN_WIDTH                 480
#define RG_SCREEN_HEIGHT                320
#define RG_SCREEN_ROTATE                0
#define RG_SCREEN_VISIBLE_AREA          {0, 0, 0, 0}
#define RG_SCREEN_SAFE_AREA             {0, 0, 0, 0}
#define RG_SCREEN_INIT()                                                                                          \
    ILI9341_CMD(0xF0, 0xC3);                 /* Command set control: unlock extension command set 2 partI */      \
    ILI9341_CMD(0xF0, 0x96);                 /* Command set control: unlock extension command set 2 partII */     \
    ILI9341_CMD(0x36, 0x68);                 /* Memory Access Control (MX|MV|BGR) -> landscape */                 \
    ILI9341_CMD(0xB4, 0x01);                 /* Display Inversion Control */                                      \
    ILI9341_CMD(0xB7, 0xC6);                 /* Entry Mode Set */                                                 \
    ILI9341_CMD(0xC0, 0x80, 0x45);           /* Power Control 1 */                                                \
    ILI9341_CMD(0xC1, 0x13);                 /* Power Control 2 */                                                \
    ILI9341_CMD(0xC2, 0xA7);                 /* Power Control 3 */                                                \
    ILI9341_CMD(0xC5, 0x0A);                 /* VCOM Control */                                                   \
    ILI9341_CMD(0xE8, 0x40, 0x8A, 0x00, 0x00, 0x29, 0x19, 0xA5, 0x33); /* Display Output Adjust */                \
    ILI9341_CMD(0xE0, 0xF0, 0x09, 0x13, 0x12, 0x12, 0x2B, 0x3C, 0x44, 0x4B, 0x1B, 0x18, 0x17, 0x1D, 0x21);        \
    ILI9341_CMD(0xE1, 0xF0, 0x09, 0x13, 0x0C, 0x0D, 0x27, 0x3B, 0x44, 0x4D, 0x0B, 0x17, 0x17, 0x1D, 0x21);        \
    ILI9341_CMD(0x21);                       /* Display Inversion ON (ST7796 panels expect this) */               \
    ILI9341_CMD(0xF0, 0x3C);                 /* Command set control: lock extension command set 2 partI */        \
    ILI9341_CMD(0xF0, 0x69);                 /* Command set control: lock extension command set 2 partII */

// Touch (XPT2046 resistive controller, shares the LCD's SPI bus with a dedicated CS pin)
#define RG_TOUCH_DRIVER                 2   // 2 = XPT2046 (SPI)
#define RG_GPIO_TOUCH_CS                GPIO_NUM_33
#define RG_GPIO_TOUCH_IRQ               GPIO_NUM_36
// Raw ADC calibration (0-4095), tune these against your specific panel for best accuracy.
#define RG_TOUCH_CAL_X0                 200
#define RG_TOUCH_CAL_X1                 3900
#define RG_TOUCH_CAL_Y0                 200
#define RG_TOUCH_CAL_Y1                 3900
#define RG_TOUCH_PANEL_WIDTH            480
#define RG_TOUCH_PANEL_HEIGHT           320
#define RG_TOUCH_SWAP_XY                0
#define RG_TOUCH_INVERT_X               0
#define RG_TOUCH_INVERT_Y               0

// Input
// Refer to rg_input.h to see all available RG_KEY_* and RG_GAMEPAD_*_MAP types
// Physical BOOT button, used as a backup shortcut to the retro-go menu
#define RG_GAMEPAD_GPIO_MAP {\
    {RG_KEY_MENU,   .num = GPIO_NUM_0,  .pullup = 1, .level = 0},\
}
// Touch-based virtual gamepad, laid out like the on-screen controls of a mobile game:
// a D-Pad cross in the bottom-left, A/B/X/Y diamond in the bottom-right, and a row of
// shoulder/menu buttons across the top. Coordinates are in RG_SCREEN_WIDTH x RG_SCREEN_HEIGHT
// space (480x320). Tune these rectangles to taste.
#define RG_GAMEPAD_TOUCH_MAP {\
    /* Top bar: L | SELECT | START | MENU | OPTION | R */               \
    {RG_KEY_L,       0,   0,  79,  49},\
    {RG_KEY_SELECT,  80,  0, 159,  49},\
    {RG_KEY_START,  160,  0, 239,  49},\
    {RG_KEY_MENU,   240,  0, 319,  49},\
    {RG_KEY_OPTION, 320,  0, 399,  49},\
    {RG_KEY_R,      400,  0, 479,  49},\
    /* D-Pad, bottom-left, cross layout */                              \
    {RG_KEY_UP,      60, 130, 119, 189},\
    {RG_KEY_LEFT,     0, 190,  59, 249},\
    {RG_KEY_RIGHT,  120, 190, 179, 249},\
    {RG_KEY_DOWN,    60, 250, 119, 319},\
    /* Face buttons, bottom-right, diamond layout (Y top, A bottom, X left, B right) */ \
    {RG_KEY_Y,      360, 130, 419, 189},\
    {RG_KEY_X,      300, 190, 359, 249},\
    {RG_KEY_B,      420, 190, 479, 249},\
    {RG_KEY_A,      360, 250, 419, 319},\
}

// Battery
#define RG_BATTERY_DRIVER             1
#define RG_BATTERY_ADC_UNIT           ADC_UNIT_1
#define RG_BATTERY_ADC_CHANNEL        ADC_CHANNEL_6  // GPIO34
#define RG_BATTERY_CALC_PERCENT(raw)  (((raw) * 2.f - 3500.f) / (4200.f - 3500.f) * 100.f)
#define RG_BATTERY_CALC_VOLTAGE(raw)  ((raw) * 2.f * 0.001f)
// NOTE: the exact voltage divider ratio isn't documented, verify/calibrate against a multimeter.

// Status LED
// The onboard indicator is a common-anode tricolor LED with one GPIO per channel
// (R=IO22, G=IO16, B=IO17). retro-go only supports a single on/off LED, so the
// green channel is used here; it's active-low (common anode).
#define RG_GPIO_LED                   GPIO_NUM_16
#define RG_GPIO_LED_INVERT            1

// SPI Display (bus is shared with the XPT2046 touch controller above)
#define RG_GPIO_LCD_MISO               GPIO_NUM_12
#define RG_GPIO_LCD_MOSI               GPIO_NUM_13
#define RG_GPIO_LCD_CLK                GPIO_NUM_14
#define RG_GPIO_LCD_CS                 GPIO_NUM_15
#define RG_GPIO_LCD_DC                 GPIO_NUM_2
#define RG_GPIO_LCD_BCKL                GPIO_NUM_27
// LCD reset is tied to the ESP32's own EN/reset line, no separate GPIO to toggle.
// #define RG_GPIO_LCD_RST              GPIO_NUM_NC

// SD Card (independent SPI bus/pins from the LCD)
#define RG_GPIO_SDSPI_MISO              GPIO_NUM_19
#define RG_GPIO_SDSPI_MOSI              GPIO_NUM_23
#define RG_GPIO_SDSPI_CLK               GPIO_NUM_18
#define RG_GPIO_SDSPI_CS                GPIO_NUM_5
