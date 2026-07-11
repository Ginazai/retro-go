#include "rg_system.h"
#include "rg_input.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef ESP_PLATFORM
#include <driver/gpio.h>
#include <driver/adc.h>
// This is a lazy way to silence deprecation notices on some esp-idf versions...
// This hardcoded value is the first thing to check if something stops working!
#define ADC_ATTEN_DB_11 3
#else
#include <SDL2/SDL.h>
#endif

#if defined(RG_GAMEPAD_TOUCH_MAP) && defined(ESP_PLATFORM)
#include <driver/spi_master.h>
#endif

#if RG_BATTERY_DRIVER == 1
#include <esp_adc_cal.h>
static esp_adc_cal_characteristics_t adc_chars;
#endif

#ifdef RG_GAMEPAD_ADC_MAP
static rg_keymap_adc_t keymap_adc[] = RG_GAMEPAD_ADC_MAP;
#endif
#ifdef RG_GAMEPAD_GPIO_MAP
static rg_keymap_gpio_t keymap_gpio[] = RG_GAMEPAD_GPIO_MAP;
#endif
#ifdef RG_GAMEPAD_I2C_MAP
static rg_keymap_i2c_t keymap_i2c[] = RG_GAMEPAD_I2C_MAP;
#endif
#ifdef RG_GAMEPAD_KBD_MAP
static rg_keymap_kbd_t keymap_kbd[] = RG_GAMEPAD_KBD_MAP;
#endif
#ifdef RG_GAMEPAD_SERIAL_MAP
static rg_keymap_serial_t keymap_serial[] = RG_GAMEPAD_SERIAL_MAP;
#endif
#ifdef RG_GAMEPAD_VIRT_MAP
static rg_keymap_virt_t keymap_virt[] = RG_GAMEPAD_VIRT_MAP;
#endif
#ifdef RG_GAMEPAD_TOUCH_MAP
static rg_keymap_touch_t keymap_touch[] = RG_GAMEPAD_TOUCH_MAP;
#if defined(ESP_PLATFORM) && RG_TOUCH_DRIVER == 2
static spi_device_handle_t touch_spi_dev;
#endif
#endif
static bool input_task_running = false;
static uint32_t gamepad_state = -1; // _Atomic
static uint32_t gamepad_mapped = 0;
static rg_battery_t battery_state = {0};

#define UPDATE_GLOBAL_MAP(keymap)                 \
    for (size_t i = 0; i < RG_COUNT(keymap); ++i) \
        gamepad_mapped |= keymap[i].key;          \

#ifdef ESP_PLATFORM
static inline int adc_get_raw(adc_unit_t unit, adc_channel_t channel)
{
    if (unit == ADC_UNIT_1)
    {
        return adc1_get_raw(channel);
    }
    else if (unit == ADC_UNIT_2)
    {
        int adc_raw_value = -1;
        if (adc2_get_raw(channel, ADC_WIDTH_MAX - 1, &adc_raw_value) != ESP_OK)
            RG_LOGE("ADC2 reading failed, this can happen while wifi is active.");
        return adc_raw_value;
    }
    RG_LOGE("Invalid ADC unit %d", (int)unit);
    return -1;
}
#endif

#if defined(RG_GAMEPAD_TOUCH_MAP)
// Fallbacks so targets don't have to define every single transform option
#ifndef RG_TOUCH_PANEL_WIDTH
#define RG_TOUCH_PANEL_WIDTH RG_SCREEN_WIDTH
#endif
#ifndef RG_TOUCH_PANEL_HEIGHT
#define RG_TOUCH_PANEL_HEIGHT RG_SCREEN_HEIGHT
#endif
#ifndef RG_TOUCH_SWAP_XY
#define RG_TOUCH_SWAP_XY 0
#endif
#ifndef RG_TOUCH_INVERT_X
#define RG_TOUCH_INVERT_X 0
#endif
#ifndef RG_TOUCH_INVERT_Y
#define RG_TOUCH_INVERT_Y 0
#endif

// Reads the raw panel coordinates from the touch controller.
// Returns false when the screen isn't currently being touched.
static bool touch_driver_read_raw(int *out_x, int *out_y)
{
#if !defined(ESP_PLATFORM)
    return false;
#elif RG_TOUCH_DRIVER == 1 // FT6336/FT6206 capacitive touch controller (I2C)
    uint8_t data[5];
    // Starting at reg 0x02: TD_STATUS, TOUCH1_XH, TOUCH1_XL, TOUCH1_YH, TOUCH1_YL
    if (!rg_i2c_read(RG_TOUCH_I2C_ADDR, 0x02, &data, sizeof(data)))
        return false;
    if ((data[0] & 0x0F) == 0) // No touch points
        return false;
    *out_x = ((data[1] & 0x0F) << 8) | data[2];
    *out_y = ((data[3] & 0x0F) << 8) | data[4];
    return true;
#elif RG_TOUCH_DRIVER == 2 // XPT2046 resistive touch controller (SPI)
    if (gpio_get_level(RG_GPIO_TOUCH_IRQ) != 0) // Active low, high = not touched
        return false;

    uint8_t rx[3];
    int raw_x = -1, raw_y = -1;

    for (int pass = 0; pass < 2; ++pass)
    {
        const uint8_t cmd = pass == 0 ? 0xD0 : 0x90; // 0xD0 = Y, 0x90 = X (12-bit, differential)
        spi_transaction_t trans = {
            .length = 24,
            .tx_data = {cmd, 0, 0},
            .rx_buffer = rx,
            .flags = SPI_TRANS_USE_TXDATA,
        };
        if (spi_device_polling_transmit(touch_spi_dev, &trans) != ESP_OK)
            return false;
        int value = ((rx[1] << 8) | rx[2]) >> 3; // 12-bit result
        if (pass == 0)
            raw_y = value;
        else
            raw_x = value;
    }

    if (raw_x < 0 || raw_y < 0)
        return false;

    // Linear calibration from raw ADC readings to panel pixel coordinates.
    // These values usually need to be tuned per physical unit.
    *out_x = (raw_x - RG_TOUCH_CAL_X0) * RG_TOUCH_PANEL_WIDTH / (RG_TOUCH_CAL_X1 - RG_TOUCH_CAL_X0);
    *out_y = (raw_y - RG_TOUCH_CAL_Y0) * RG_TOUCH_PANEL_HEIGHT / (RG_TOUCH_CAL_Y1 - RG_TOUCH_CAL_Y0);
    *out_x = RG_MAX(0, RG_MIN(RG_TOUCH_PANEL_WIDTH - 1, *out_x));
    *out_y = RG_MAX(0, RG_MIN(RG_TOUCH_PANEL_HEIGHT - 1, *out_y));
    return true;
#else
    #warning "RG_GAMEPAD_TOUCH_MAP is defined but RG_TOUCH_DRIVER is not supported!"
    return false;
#endif
}

// Reads the touch controller and applies the target's rotation/orientation transform,
// returning coordinates in RG_SCREEN_WIDTH x RG_SCREEN_HEIGHT space.
static bool touch_driver_read(int *out_x, int *out_y)
{
    int x, y;
    if (!touch_driver_read_raw(&x, &y))
        return false;

#if RG_TOUCH_SWAP_XY
    { int t = x; x = y; y = t; }
#endif
#if RG_TOUCH_INVERT_X
    x = RG_SCREEN_WIDTH - 1 - x;
#endif
#if RG_TOUCH_INVERT_Y
    y = RG_SCREEN_HEIGHT - 1 - y;
#endif

    if (out_x) *out_x = x;
    if (out_y) *out_y = y;
    return true;
}
#endif // RG_GAMEPAD_TOUCH_MAP

bool rg_input_read_battery_raw(rg_battery_t *out)
{
    uint32_t raw_value = 0;
    bool present = true;
    bool charging = false;

#if RG_BATTERY_DRIVER == 1 /* ADC */
    for (int i = 0; i < 4; ++i)
    {
        int value = adc_get_raw(RG_BATTERY_ADC_UNIT, RG_BATTERY_ADC_CHANNEL);
        if (value < 0)
            return false;
        raw_value += esp_adc_cal_raw_to_voltage(value, &adc_chars);
    }
    raw_value /= 4;
#elif RG_BATTERY_DRIVER == 2 /* I2C */
    uint8_t data[5];
    if (!rg_i2c_read(0x20, -1, &data, 5))
        return false;
    raw_value = data[4];
    charging = data[4] == 255;
#else
    return false;
#endif

    if (!out)
        return true;

    *out = (rg_battery_t){
        .level = RG_MAX(0.f, RG_MIN(100.f, RG_BATTERY_CALC_PERCENT(raw_value))),
        .volts = RG_BATTERY_CALC_VOLTAGE(raw_value),
        .present = present,
        .charging = charging,
    };
    return true;
}

bool rg_input_read_gamepad_raw(uint32_t *out)
{
    uint32_t state = 0;

#if defined(RG_GAMEPAD_ADC_MAP)
    static int old_adc_values[RG_COUNT(keymap_adc)];
    for (size_t i = 0; i < RG_COUNT(keymap_adc); ++i)
    {
        const rg_keymap_adc_t *mapping = &keymap_adc[i];
        int value = adc_get_raw(mapping->unit, mapping->channel);
        if (value >= mapping->min && value <= mapping->max)
        {
            if (abs(old_adc_values[i] - value) < RG_GAMEPAD_ADC_FILTER_WINDOW)
                state |= mapping->key;
            // else
            //     RG_LOGD("Rejected input: %d", old_adc_values[i] - value);
            old_adc_values[i] = value;
        }
    }
#endif

#if defined(RG_GAMEPAD_GPIO_MAP)
    for (size_t i = 0; i < RG_COUNT(keymap_gpio); ++i)
    {
        const rg_keymap_gpio_t *mapping = &keymap_gpio[i];
        if (gpio_get_level(mapping->num) == mapping->level)
            state |= mapping->key;
    }
#endif

#if defined(RG_GAMEPAD_I2C_MAP)
    uint32_t buttons = 0;
#if defined(RG_I2C_GPIO_DRIVER)
    int data0 = rg_i2c_gpio_read_port(0), data1 = rg_i2c_gpio_read_port(1);
    if (data0 > -1) // && data1 > -1)
    {
        buttons = (data1 << 8) | (data0);
#elif defined(RG_TARGET_T_DECK_PLUS)
    uint8_t data[5];
    if (rg_i2c_read(T_DECK_KBD_ADDRESS, -1, &data, 5))
    {
        buttons = ((data[0] << 25) | (data[1] << 18) | (data[2] << 11) | ((data[3] & 0xF8) << 4) | (data[4]));
#else
    uint8_t data[5];
    if (rg_i2c_read(RG_I2C_GPIO_ADDR, -1, &data, 5))
    {
        buttons = (data[2] << 8) | (data[1]);
#endif
        for (size_t i = 0; i < RG_COUNT(keymap_i2c); ++i)
        {
            const rg_keymap_i2c_t *mapping = &keymap_i2c[i];
            if (((buttons >> mapping->num) & 1) == mapping->level)
                state |= mapping->key;
        }
    }
#endif

#if defined(RG_GAMEPAD_KBD_MAP)
#ifdef RG_TARGET_SDL2
    int numkeys = 0;
    const uint8_t *keys = SDL_GetKeyboardState(&numkeys);
    for (size_t i = 0; i < RG_COUNT(keymap_kbd); ++i)
    {
        const rg_keymap_kbd_t *mapping = &keymap_kbd[i];
        if (mapping->src < 0 || mapping->src >= numkeys)
            continue;
        if (keys[mapping->src])
            state |= mapping->key;
    }
#else
#warning "not implemented"
#endif
#endif

#if defined(RG_GAMEPAD_SERIAL_MAP)
    gpio_set_level(RG_GPIO_GAMEPAD_LATCH, 0);
    rg_usleep(5);
    gpio_set_level(RG_GPIO_GAMEPAD_LATCH, 1);
    rg_usleep(1);
    uint32_t buttons = 0;
    for (int i = 0; i < 16; i++)
    {
        buttons |= gpio_get_level(RG_GPIO_GAMEPAD_DATA) << (15 - i);
        gpio_set_level(RG_GPIO_GAMEPAD_CLOCK, 0);
        rg_usleep(1);
        gpio_set_level(RG_GPIO_GAMEPAD_CLOCK, 1);
        rg_usleep(1);
    }
    for (size_t i = 0; i < RG_COUNT(keymap_serial); ++i)
    {
        const rg_keymap_serial_t *mapping = &keymap_serial[i];
        if (((buttons >> mapping->num) & 1) == mapping->level)
            state |= mapping->key;
    }
#endif

#if defined(RG_GAMEPAD_TOUCH_MAP)
    {
        int tx, ty;
        if (touch_driver_read(&tx, &ty))
        {
            for (size_t i = 0; i < RG_COUNT(keymap_touch); ++i)
            {
                const rg_keymap_touch_t *mapping = &keymap_touch[i];
                if (tx >= mapping->x0 && tx <= mapping->x1 && ty >= mapping->y0 && ty <= mapping->y1)
                    state |= mapping->key;
            }
        }
    }
#endif

#if defined(RG_GAMEPAD_VIRT_MAP)
    for (size_t i = 0; i < RG_COUNT(keymap_virt); ++i)
    {
        if (state == keymap_virt[i].src)
            state = keymap_virt[i].key;
    }
#endif

    if (out)
        *out = state;
    return true;
}

static void input_task(void *arg)
{
    uint8_t debounce[RG_KEY_COUNT];
    uint32_t local_gamepad_state = 0;
    uint32_t state;
    int64_t next_battery_update = 0;

    // Start the task with debounce history full to allow a button held during boot to be detected
    memset(debounce, 0xFF, sizeof(debounce));
    input_task_running = true;

    while (input_task_running)
    {
        if (rg_input_read_gamepad_raw(&state))
        {
            for (int i = 0; i < RG_KEY_COUNT; ++i)
            {
                uint32_t val = ((debounce[i] << 1) | ((state >> i) & 1));
                debounce[i] = val & 0xFF;

                if ((val & ((1 << RG_GAMEPAD_DEBOUNCE_PRESS) - 1)) == ((1 << RG_GAMEPAD_DEBOUNCE_PRESS) - 1))
                {
                    local_gamepad_state |= (1 << i); // Pressed
                }
                else if ((val & ((1 << RG_GAMEPAD_DEBOUNCE_RELEASE) - 1)) == 0)
                {
                    local_gamepad_state &= ~(1 << i); // Released
                }
            }
            gamepad_state = local_gamepad_state;
        }

        if (rg_system_timer() >= next_battery_update)
        {
            rg_battery_t temp = {0};
            if (rg_input_read_battery_raw(&temp))
            {
                if (fabsf(battery_state.level - temp.level) < RG_BATTERY_UPDATE_THRESHOLD)
                    temp.level = battery_state.level;
                if (fabsf(battery_state.volts - temp.volts) < RG_BATTERY_UPDATE_THRESHOLD_VOLT)
                    temp.volts = battery_state.volts;
            }
            battery_state = temp;
            next_battery_update = rg_system_timer() + 2 * 1000000; // update every 2 seconds
        }

        rg_task_delay(10);
    }

    input_task_running = false;
    gamepad_state = -1;
}

void rg_input_init(void)
{
    RG_ASSERT(!input_task_running, "Input already initialized!");

#if defined(RG_GAMEPAD_ADC_MAP)
    RG_LOGI("Initializing ADC gamepad driver...");
    adc1_config_width(ADC_WIDTH_MAX - 1);
    for (size_t i = 0; i < RG_COUNT(keymap_adc); ++i)
    {
        const rg_keymap_adc_t *mapping = &keymap_adc[i];
        if (mapping->unit == ADC_UNIT_1)
            adc1_config_channel_atten(mapping->channel, mapping->atten);
        else if (mapping->unit == ADC_UNIT_2)
            adc2_config_channel_atten(mapping->channel, mapping->atten);
        else
            RG_LOGE("Invalid ADC unit %d!", (int)mapping->unit);
    }
    UPDATE_GLOBAL_MAP(keymap_adc);
#endif

#if defined(RG_GAMEPAD_GPIO_MAP)
    RG_LOGI("Initializing GPIO gamepad driver...");
    for (size_t i = 0; i < RG_COUNT(keymap_gpio); ++i)
    {
        const rg_keymap_gpio_t *mapping = &keymap_gpio[i];
        gpio_set_direction(mapping->num, GPIO_MODE_INPUT);
        if (mapping->pullup && mapping->pulldown)
            gpio_set_pull_mode(mapping->num, GPIO_PULLUP_PULLDOWN);
        else if (mapping->pullup || mapping->pulldown)
            gpio_set_pull_mode(mapping->num, mapping->pullup ? GPIO_PULLUP_ONLY : GPIO_PULLDOWN_ONLY);
        else
            gpio_set_pull_mode(mapping->num, GPIO_FLOATING);
    }
    UPDATE_GLOBAL_MAP(keymap_gpio);
#endif

#if defined(RG_GAMEPAD_I2C_MAP)
    RG_LOGI("Initializing I2C gamepad driver...");
    rg_i2c_init();
#if defined(RG_I2C_GPIO_DRIVER)
    for (size_t i = 0; i < RG_COUNT(keymap_i2c); ++i)
    {
        const rg_keymap_i2c_t *mapping = &keymap_i2c[i];
        if (mapping->pullup)
            rg_i2c_gpio_set_direction(mapping->num, RG_GPIO_INPUT_PULLUP);
        else
            rg_i2c_gpio_set_direction(mapping->num, RG_GPIO_INPUT);
    }
#elif defined(RG_TARGET_T_DECK_PLUS)
    rg_i2c_write_byte(T_DECK_KBD_ADDRESS, -1, T_DECK_KBD_MODE_RAW_CMD);
#endif
    UPDATE_GLOBAL_MAP(keymap_i2c);
#endif

#if defined(RG_GAMEPAD_KBD_MAP)
    RG_LOGI("Initializing KBD gamepad driver...");
    UPDATE_GLOBAL_MAP(keymap_kbd);
#endif

#if defined(RG_GAMEPAD_SERIAL_MAP)
    RG_LOGI("Initializing SERIAL gamepad driver...");
    gpio_set_direction(RG_GPIO_GAMEPAD_CLOCK, GPIO_MODE_OUTPUT);
    gpio_set_direction(RG_GPIO_GAMEPAD_LATCH, GPIO_MODE_OUTPUT);
    gpio_set_direction(RG_GPIO_GAMEPAD_DATA, GPIO_MODE_INPUT);
    gpio_set_level(RG_GPIO_GAMEPAD_LATCH, 0);
    gpio_set_level(RG_GPIO_GAMEPAD_CLOCK, 1);
    UPDATE_GLOBAL_MAP(keymap_serial);
#endif

#if defined(RG_GAMEPAD_TOUCH_MAP)
    RG_LOGI("Initializing TOUCH gamepad driver...");
#if RG_TOUCH_DRIVER == 1 // FT6336/FT6206 (I2C)
    rg_i2c_init();
#ifdef RG_GPIO_TOUCH_RST
    gpio_set_direction(RG_GPIO_TOUCH_RST, GPIO_MODE_OUTPUT);
    gpio_set_level(RG_GPIO_TOUCH_RST, 0);
    rg_usleep(10 * 1000);
    gpio_set_level(RG_GPIO_TOUCH_RST, 1);
    rg_usleep(50 * 1000);
#endif
#ifdef RG_GPIO_TOUCH_IRQ
    gpio_set_direction(RG_GPIO_TOUCH_IRQ, GPIO_MODE_INPUT);
#endif
#elif RG_TOUCH_DRIVER == 2 // XPT2046 (SPI, shares the LCD bus)
    {
        const spi_bus_config_t buscfg = {
            .miso_io_num = RG_GPIO_LCD_MISO,
            .mosi_io_num = RG_GPIO_LCD_MOSI,
            .sclk_io_num = RG_GPIO_LCD_CLK,
            .quadwp_io_num = -1,
            .quadhd_io_num = -1,
        };
        esp_err_t ret = spi_bus_initialize(RG_SCREEN_HOST, &buscfg, SPI_DMA_CH_AUTO);
        RG_ASSERT(ret == ESP_OK || ret == ESP_ERR_INVALID_STATE, "spi_bus_initialize (touch) failed.");

        const spi_device_interface_config_t devcfg = {
            .clock_speed_hz = 1 * 1000 * 1000, // XPT2046 is slow, keep it well under its max (~2MHz)
            .mode = 0,
            .spics_io_num = RG_GPIO_TOUCH_CS,
            .queue_size = 1,
            .flags = SPI_DEVICE_NO_DUMMY,
        };
        ret = spi_bus_add_device(RG_SCREEN_HOST, &devcfg, &touch_spi_dev);
        RG_ASSERT(ret == ESP_OK, "spi_bus_add_device (touch) failed.");
    }
#ifdef RG_GPIO_TOUCH_IRQ
    gpio_set_direction(RG_GPIO_TOUCH_IRQ, GPIO_MODE_INPUT);
#endif
#else
    #warning "RG_GAMEPAD_TOUCH_MAP is defined but RG_TOUCH_DRIVER is not supported!"
#endif
    UPDATE_GLOBAL_MAP(keymap_touch);
#endif

#if RG_BATTERY_DRIVER == 1 /* ADC */
    RG_LOGI("Initializing ADC battery driver...");
    if (RG_BATTERY_ADC_UNIT == ADC_UNIT_1)
    {
        adc1_config_width(ADC_WIDTH_MAX - 1); // there is no adc2_config_width
        adc1_config_channel_atten(RG_BATTERY_ADC_CHANNEL, ADC_ATTEN_DB_11);
        esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_11, ADC_WIDTH_MAX - 1, 1100, &adc_chars);
    }
    else if (RG_BATTERY_ADC_UNIT == ADC_UNIT_2)
    {
        adc2_config_channel_atten(RG_BATTERY_ADC_CHANNEL, ADC_ATTEN_DB_11);
        esp_adc_cal_characterize(ADC_UNIT_2, ADC_ATTEN_DB_11, ADC_WIDTH_MAX - 1, 1100, &adc_chars);
    }
    else
    {
        RG_LOGE("Only ADC1 and ADC2 are supported for ADC battery driver!");
    }
#endif

    // The first read returns bogus data in some drivers, waste it.
    rg_input_read_gamepad_raw(NULL);

    // Start background polling
    rg_task_create("rg_input", &input_task, NULL, 3 * 1024, RG_TASK_PRIORITY_6, 1);
    while (gamepad_state == -1)
        rg_task_yield();
    RG_LOGI("Input ready. state=" PRINTF_BINARY_16 "\n", PRINTF_BINVAL_16(gamepad_state));
}

void rg_input_deinit(void)
{
    input_task_running = false;
    // while (gamepad_state != -1)
    //     rg_task_yield();
    RG_LOGI("Input terminated.\n");
}

bool rg_input_key_is_present(rg_key_t mask)
{
    return (gamepad_mapped & mask) == mask;
}

uint32_t rg_input_read_gamepad(void)
{
#ifdef RG_TARGET_SDL2
    SDL_PumpEvents();
#endif
    return gamepad_state;
}

bool rg_input_key_is_pressed(rg_key_t mask)
{
    return (bool)(rg_input_read_gamepad() & mask);
}

bool rg_input_wait_for_key(rg_key_t mask, bool pressed, int timeout_ms)
{
    int64_t expiration = timeout_ms < 0 ? INT64_MAX : (rg_system_timer() + timeout_ms * 1000);
    while (rg_input_key_is_pressed(mask) != pressed)
    {
        if (rg_system_timer() > expiration)
            return false;
        rg_task_delay(10);
    }
    return true;
}

rg_battery_t rg_input_read_battery(void)
{
    return battery_state;
}

bool rg_input_read_touch(int *x, int *y)
{
#if defined(RG_GAMEPAD_TOUCH_MAP)
    return touch_driver_read(x, y);
#else
    return false;
#endif
}

const char *rg_input_get_key_name(rg_key_t key)
{
    switch (key)
    {
    case RG_KEY_UP: return "Up";
    case RG_KEY_RIGHT: return "Right";
    case RG_KEY_DOWN: return "Down";
    case RG_KEY_LEFT: return "Left";
    case RG_KEY_SELECT: return "Select";
    case RG_KEY_START: return "Start";
    case RG_KEY_MENU: return "Menu";
    case RG_KEY_OPTION: return "Option";
    case RG_KEY_A: return "A";
    case RG_KEY_B: return "B";
    case RG_KEY_X: return "X";
    case RG_KEY_Y: return "Y";
    case RG_KEY_L: return "Left Shoulder";
    case RG_KEY_R: return "Right Shoulder";
    case RG_KEY_NONE: return "None";
    default: return "Unknown";
    }
}
