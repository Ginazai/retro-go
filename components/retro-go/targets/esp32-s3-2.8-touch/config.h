// Target: LCD Wiki "2.8inch ESP32-S3 Display" (ES3C28P / ES3N28P)
// https://www.lcdwiki.com/2.8inch_ESP32-S3_Display
//
// 240x320 IPS panel (ILI9341V) + FT6336G capacitive touch (I2C), driven by an
// onboard ESP32-S3. This board has no physical gamepad buttons, so it is set up
// as a touch-only device: the touchscreen is carved into on-screen zones that act
// like buttons, similar to the on-screen controls found in mobile games. The BOOT
// button (GPIO0) is also mapped as a physical MENU shortcut.
//
// NOTE: touch zone coordinates below assume the default RG_SCREEN_ROTATE/RG_TOUCH_*
// values in this file. If you change the screen rotation, the touch zones (and/or
// RG_TOUCH_SWAP_XY / RG_TOUCH_INVERT_X / RG_TOUCH_INVERT_Y) must be updated to match.

// Target definition
#define RG_TARGET_NAME              "ESP32-S3-2.8-TOUCH"

// Storage (native 4-bit SDIO bus wired as SDMMC 1-bit, no CS line is exposed)
#define RG_STORAGE_ROOT              "/sd"
// #define RG_STORAGE_SDSPI_HOST      SPI3_HOST
// #define RG_STORAGE_SDSPI_SPEED     SDMMC_FREQ_DEFAULT
#define RG_STORAGE_SDMMC_HOST        SDMMC_HOST_SLOT_1
#define RG_STORAGE_SDMMC_SPEED       SDMMC_FREQ_DEFAULT
// #define RG_STORAGE_FLASH_PARTITION "vfs"

// I2C bus (shared with the FT6336G touch controller)
#define RG_GPIO_I2C_SDA              GPIO_NUM_16
#define RG_GPIO_I2C_SCL              GPIO_NUM_15

// Audio (onboard I2S codec + amplifier)
#define RG_AUDIO_USE_INT_DAC         0   // 0 = Disable, 1 = GPIO25, 2 = GPIO26, 3 = Both
#define RG_AUDIO_USE_EXT_DAC         1   // 0 = Disable, 1 = Enable

// Video
#define RG_SCREEN_DRIVER             0   // 0 = ILI9341/ST7789 (ST7796 is also command-compatible)
#define RG_SCREEN_HOST                SPI2_HOST
#define RG_SCREEN_SPEED               SPI_MASTER_FREQ_40M // Panel is rated for 40-80MHz, start conservative
#define RG_SCREEN_BACKLIGHT           1
#define RG_SCREEN_WIDTH               320
#define RG_SCREEN_HEIGHT              240
#define RG_SCREEN_ROTATE              0
#define RG_SCREEN_VISIBLE_AREA        {0, 0, 0, 0}
#define RG_SCREEN_SAFE_AREA           {0, 0, 0, 0}
#define RG_SCREEN_INIT()                                                                                         \
    ILI9341_CMD(0xCF, 0x00, 0xc3, 0x30);                                                                         \
    ILI9341_CMD(0xED, 0x64, 0x03, 0x12, 0x81);                                                                   \
    ILI9341_CMD(0xE8, 0x85, 0x00, 0x78);                                                                         \
    ILI9341_CMD(0xCB, 0x39, 0x2c, 0x00, 0x34, 0x02);                                                             \
    ILI9341_CMD(0xF7, 0x20);                                                                                     \
    ILI9341_CMD(0xEA, 0x00, 0x00);                                                                               \
    ILI9341_CMD(0xC0, 0x1B);                 /* Power control   //VRH[5:0] */                                    \
    ILI9341_CMD(0xC1, 0x12);                 /* Power control   //SAP[2:0];BT[3:0] */                            \
    ILI9341_CMD(0xC5, 0x32, 0x3C);           /* VCM control */                                                   \
    ILI9341_CMD(0xC7, 0x91);                 /* VCM control2 */                                                  \
    ILI9341_CMD(0x36, 0x68);                 /* Memory Access Control (MX|MV|BGR) -> landscape */                \
    ILI9341_CMD(0xB1, 0x00, 0x10);           /* Frame Rate Control (1B=70, 1F=61, 10=119) */                     \
    ILI9341_CMD(0xB6, 0x0A, 0xA2);           /* Display Function Control */                                      \
    ILI9341_CMD(0xF6, 0x01, 0x30);                                                                               \
    ILI9341_CMD(0xF2, 0x00);                 /* 3Gamma Function Disable */                                       \
    ILI9341_CMD(0x26, 0x01);                 /* Gamma curve selected */                                          \
    ILI9341_CMD(0xE0, 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1, 0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00); \
    ILI9341_CMD(0xE1, 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1, 0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F); \
    ILI9341_CMD(0x21);                       /* Display Inversion ON - most of these ILI9341V panels need   */  \
                                              /* this or colors render as a negative. Try removing/swapping  */  \
                                              /* to 0x20 (INVOFF) if colors are still wrong after this fix.  */

// Touch (FT6336G capacitive controller over I2C)
#define RG_TOUCH_DRIVER               1   // 1 = FT6336/FT6206 family (I2C)
#define RG_TOUCH_I2C_ADDR             0x38
#define RG_GPIO_TOUCH_RST             GPIO_NUM_18
#define RG_GPIO_TOUCH_IRQ             GPIO_NUM_17
// The FT6336 reports directly in panel pixel coordinates (240 wide x 320 tall, portrait).
// The screen is used in landscape (320x240), so swap X/Y to match RG_SCREEN_ROTATE above.
#define RG_TOUCH_PANEL_WIDTH          240
#define RG_TOUCH_PANEL_HEIGHT         320
#define RG_TOUCH_SWAP_XY              1
#define RG_TOUCH_INVERT_X             0
#define RG_TOUCH_INVERT_Y             1

// Input
// Refer to rg_input.h to see all available RG_KEY_* and RG_GAMEPAD_*_MAP types
// Physical BOOT button, used as a backup shortcut to the retro-go menu
#define RG_GAMEPAD_GPIO_MAP {\
    {RG_KEY_MENU,   .num = GPIO_NUM_0,  .pullup = 1, .level = 0},\
}
// Touch-based virtual gamepad, laid out like the on-screen controls of a mobile game:
// a D-Pad cross in the bottom-left, A/B/X/Y diamond in the bottom-right, and a row of
// shoulder/menu buttons across the top. Coordinates are in RG_SCREEN_WIDTH x RG_SCREEN_HEIGHT
// space (320x240). Tune these rectangles to taste.
#define RG_GAMEPAD_TOUCH_MAP {\
    /* Top bar: L | SELECT | START | MENU | OPTION | R */               \
    {RG_KEY_L,      0,   0,  53,  39},\
    {RG_KEY_SELECT, 53,  0, 106,  39},\
    {RG_KEY_START, 107,  0, 159,  39},\
    {RG_KEY_MENU,  160,  0, 212,  39},\
    {RG_KEY_OPTION,213,  0, 266,  39},\
    {RG_KEY_R,     267,  0, 319,  39},\
    /* D-Pad, bottom-left, cross layout */                              \
    {RG_KEY_UP,     40, 100,  79, 146},\
    {RG_KEY_LEFT,    0, 147,  39, 193},\
    {RG_KEY_RIGHT,  80, 147, 119, 193},\
    {RG_KEY_DOWN,   40, 194,  79, 239},\
    /* Face buttons, bottom-right, diamond layout (Y top, A bottom, X left, B right) */ \
    {RG_KEY_Y,     240, 100, 279, 146},\
    {RG_KEY_X,     200, 147, 239, 193},\
    {RG_KEY_B,     280, 147, 319, 193},\
    {RG_KEY_A,     240, 194, 279, 239},\
}

// Battery
#define RG_BATTERY_DRIVER            1
#define RG_BATTERY_ADC_UNIT          ADC_UNIT_1
#define RG_BATTERY_ADC_CHANNEL       ADC_CHANNEL_8  // GPIO9
#define RG_BATTERY_CALC_PERCENT(raw) (((raw) * 2.f - 3500.f) / (4200.f - 3500.f) * 100.f)
#define RG_BATTERY_CALC_VOLTAGE(raw) ((raw) * 2.f * 0.001f)
// NOTE: the exact voltage divider ratio isn't documented, verify/calibrate against a multimeter.

// Status LED
// The onboard indicator is a single-wire addressable RGB LED (GPIO42), which is not
// compatible with retro-go's simple on/off RG_GPIO_LED. Leave undefined.
// #define RG_GPIO_LED                GPIO_NUM_42

// SPI Display
#define RG_GPIO_LCD_MISO              GPIO_NUM_13
#define RG_GPIO_LCD_MOSI              GPIO_NUM_11
#define RG_GPIO_LCD_CLK               GPIO_NUM_12
#define RG_GPIO_LCD_CS                GPIO_NUM_10
#define RG_GPIO_LCD_DC                GPIO_NUM_46
#define RG_GPIO_LCD_BCKL               GPIO_NUM_45
// LCD reset is tied to the ESP32-S3's own EN/reset line, no separate GPIO to toggle.
// #define RG_GPIO_LCD_RST             GPIO_NUM_NC

// SD Card (native SDIO, 1-bit mode)
#define RG_GPIO_SDSPI_CLK             GPIO_NUM_38
#define RG_GPIO_SDSPI_CMD             GPIO_NUM_40
#define RG_GPIO_SDSPI_D0              GPIO_NUM_39

// Onboard I2S audio codec
#define RG_GPIO_SND_I2S_BCK            GPIO_NUM_5
#define RG_GPIO_SND_I2S_WS             GPIO_NUM_7
#define RG_GPIO_SND_I2S_DATA           GPIO_NUM_6
#define RG_GPIO_SND_AMP_ENABLE         GPIO_NUM_1
#define RG_GPIO_SND_AMP_ENABLE_INVERT  1  // Audio output enable signal is active-low on this board
