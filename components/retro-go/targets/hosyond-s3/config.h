// Target definition
#define RG_TARGET_NAME             "HOSYOND-S3-28"

// Storage
#define RG_STORAGE_ROOT             "/sd"
// #define RG_STORAGE_SDSPI_HOST       SPI3_HOST
// #define RG_STORAGE_SDSPI_SPEED      SDMMC_FREQ_DEFAULT
#define RG_STORAGE_SDMMC_HOST       SDMMC_HOST_SLOT_1
#define RG_STORAGE_SDMMC_SPEED      SDMMC_FREQ_DEFAULT
// #define RG_STORAGE_FLASH_PARTITION  "vfs"

// Audio
#define RG_AUDIO_USE_INT_DAC        0   // 0 = Disable, 1 = GPIO25, 2 = GPIO26, 3 = Both
#define RG_AUDIO_USE_EXT_DAC        1   // 0 = Disable, 1 = Enable

// Video
#define RG_SCREEN_DRIVER            0   // 0 = ILI9341/ST7789
#define RG_SCREEN_HOST              SPI2_HOST
#define RG_SCREEN_SPEED             SPI_MASTER_FREQ_40M // SPI_MASTER_FREQ_80M
#define RG_SCREEN_BACKLIGHT         1
#define RG_SCREEN_WIDTH             320
#define RG_SCREEN_HEIGHT            240
#define RG_SCREEN_ROTATE            1
#define RG_SCREEN_VISIBLE_AREA      {0, 0, 0, 0}
#define RG_SCREEN_SAFE_AREA         {0, 0, 0, 0}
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
    ILI9341_CMD(0x36, 0x68);                 /* Memory Access Control  (MX|MV|BGR) */                            \
    ILI9341_CMD(0xB1, 0x00, 0x10);           /* Frame Rate Control (1B=70, 1F=61, 10=119) */                     \
    ILI9341_CMD(0xB6, 0x0A, 0xA2);           /* Display Function Control */                                      \
    ILI9341_CMD(0xF6, 0x01, 0x30);                                                                               \
    ILI9341_CMD(0xF2, 0x00);                 /* 3Gamma Function Disable */                                       \
    ILI9341_CMD(0x26, 0x01);                 /* Gamma curve selected */                                          \
    ILI9341_CMD(0xE0, 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1, 0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00); \
    ILI9341_CMD(0xE1, 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1, 0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F);


// Input
// Refer to rg_input.h to see all available RG_KEY_* and RG_GAMEPAD_*_MAP types
// Hosyond gamepad GPIO map
/*#define RG_GAMEPAD_GPIO_MAP {\
    {RG_KEY_UP,     .num = GPIO_NUM_2,  .pullup = 1, .level = 0},\
    {RG_KEY_DOWN,   .num = GPIO_NUM_3,  .pullup = 1, .level = 0},\
    {RG_KEY_LEFT,   .num = GPIO_NUM_14, .pullup = 1, .level = 0},\
    {RG_KEY_RIGHT,  .num = GPIO_NUM_21, .pullup = 1, .level = 0},\
    {RG_KEY_MENU,   .num = GPIO_NUM_0,  .pullup = 1, .level = 0},\
}
*/

// TESTING
#define RG_GAMEPAD_GPIO_MAP {\
    {RG_KEY_UP,   .num = GPIO_NUM_15, .pullup = 1, .level = 0},\
    {RG_KEY_DOWN, .num = GPIO_NUM_16, .pullup = 1, .level = 0},\
    {RG_KEY_MENU, .num = GPIO_NUM_0,  .pullup = 1, .level = 0},\
}

/* #define RG_GAMEPAD_I2C_MAP {\
    {RG_KEY_A,      .num = 0, .pullup = 1, .level = 0},\
    {RG_KEY_B,      .num = 1, .pullup = 1, .level = 0},\
    {RG_KEY_START,  .num = 2, .pullup = 1, .level = 0},\
    {RG_KEY_SELECT, .num = 3, .pullup = 1, .level = 0},\
    {RG_KEY_OPTION, .num = 4, .pullup = 1, .level = 0},\
} */

// Battery
#define RG_BATTERY_DRIVER           1
#define RG_BATTERY_ADC_UNIT         ADC_UNIT_1
#define RG_BATTERY_ADC_CHANNEL      ADC_CHANNEL_3
#define RG_BATTERY_CALC_PERCENT(raw) (((raw) * 2.f - 3500.f) / (4200.f - 3500.f) * 100.f)
#define RG_BATTERY_CALC_VOLTAGE(raw) ((raw) * 2.f * 0.001f)


// Status LED
#define RG_GPIO_LED                 GPIO_NUM_42

// SPI Display (back up working)
// #define RG_GPIO_LCD_MISO            GPIO_NUM_NC
// #define RG_GPIO_LCD_MOSI            GPIO_NUM_12
// #define RG_GPIO_LCD_CLK             GPIO_NUM_48
// #define RG_GPIO_LCD_CS              GPIO_NUM_NC
// #define RG_GPIO_LCD_DC              GPIO_NUM_47
// #define RG_GPIO_LCD_BCKL            GPIO_NUM_39
// #define RG_GPIO_LCD_RST             GPIO_NUM_3

// #define RG_GPIO_SDSPI_MISO          GPIO_NUM_9
// #define RG_GPIO_SDSPI_MOSI          GPIO_NUM_11
// #define RG_GPIO_SDSPI_CLK           GPIO_NUM_13
// #define RG_GPIO_SDSPI_CS            GPIO_NUM_10

// Hosyond pinout
#define RG_GPIO_SDSPI_CLK           RG_GPIO_SDMMC_CLK
#define RG_GPIO_SDSPI_CMD           RG_GPIO_SDMMC_CMD
#define RG_GPIO_SDSPI_D0            RG_GPIO_SDMMC_D0
#define RG_GPIO_SDSPI_D1            RG_GPIO_SDMMC_D1
#define RG_GPIO_SDSPI_D2            RG_GPIO_SDMMC_D2
#define RG_GPIO_SDSPI_D3            RG_GPIO_SDMMC_D3

#define RG_GPIO_LCD_MISO            GPIO_NUM_13
#define RG_GPIO_LCD_MOSI            GPIO_NUM_11
#define RG_GPIO_LCD_CLK             GPIO_NUM_12
#define RG_GPIO_LCD_CS              GPIO_NUM_10
#define RG_GPIO_LCD_DC              GPIO_NUM_46
#define RG_GPIO_LCD_BCKL            GPIO_NUM_45
#define RG_GPIO_LCD_RST             GPIO_NUM_NC  // Shared with CHIP_PU

#define RG_GPIO_SDMMC_CLK           GPIO_NUM_38
#define RG_GPIO_SDMMC_CMD           GPIO_NUM_40
#define RG_GPIO_SDMMC_D0            GPIO_NUM_39
#define RG_GPIO_SDMMC_D1            GPIO_NUM_41
#define RG_GPIO_SDMMC_D2            GPIO_NUM_48
#define RG_GPIO_SDMMC_D3            GPIO_NUM_47

// External I2S DAC
// #define RG_GPIO_SND_I2S_BCK         41
// #define RG_GPIO_SND_I2S_WS          42
// #define RG_GPIO_SND_I2S_DATA        40
// #define RG_GPIO_SND_AMP_ENABLE      18

// Hosyond audio pinout
#define RG_GPIO_SND_I2S_BCK         GPIO_NUM_5
#define RG_GPIO_SND_I2S_WS          GPIO_NUM_7
#define RG_GPIO_SND_I2S_DATA        GPIO_NUM_6
#define RG_GPIO_SND_AMP_ENABLE      GPIO_NUM_1   // Low = ON — descomentar

// #define RG_I2C_GPIO_DRIVER
// #define RG_I2C_GPIO_ADDR   0x20
// #define RG_GPIO_I2C_SDA    GPIO_NUM_16
// #define RG_GPIO_I2C_SCL    GPIO_NUM_15