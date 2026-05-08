// st7789.cpp
// 对应 Python: st7789_lcd.py
// 职责: ST7789 LCD 驱动实现
//   SPI Mode 3（polarity=1, phase=1），40MHz，MSB first
//   初始化序列: SWRESET → SLPOUT → COLMOD(65K/16bit) → MADCTL(rotation=3) → INVON → NORON → DISPON

#include "st7789.h"
#include "hardware/gpio.h"
#include <string.h>

// ----- ST7789 寄存器 -----
#define ST7789_SWRESET  0x01
#define ST7789_SLPOUT   0x11
#define ST7789_NORON    0x13
#define ST7789_INVON    0x21
#define ST7789_DISPON   0x29
#define ST7789_CASET    0x2A
#define ST7789_RASET    0x2B
#define ST7789_RAMWR    0x2C
#define ST7789_MADCTL   0x36
#define ST7789_COLMOD   0x3A

// rotation=3 对应 MADCTL=0xA0（320×240 横屏），xstart=0，ystart=0
#define MADCTL_ROT3     0xA0
#define COLMOD_65K_16   0x55

static inline void cs_select()   { gpio_put(LCD_PIN_CS, 0); }
static inline void cs_deselect() { gpio_put(LCD_PIN_CS, 1); }
static inline void dc_cmd()      { gpio_put(LCD_PIN_DC, 0); }
static inline void dc_data()     { gpio_put(LCD_PIN_DC, 1); }

static void write_cmd(uint8_t cmd) {
    cs_select();
    dc_cmd();
    spi_write_blocking(LCD_SPI_PORT, &cmd, 1);
    cs_deselect();
}

static void write_data(const uint8_t *data, size_t len) {
    cs_select();
    dc_data();
    spi_write_blocking(LCD_SPI_PORT, data, len);
    cs_deselect();
}

static void write_cmd_data(uint8_t cmd, const uint8_t *data, size_t len) {
    cs_select();
    dc_cmd();
    spi_write_blocking(LCD_SPI_PORT, &cmd, 1);
    if (data && len) {
        dc_data();
        spi_write_blocking(LCD_SPI_PORT, data, len);
    }
    cs_deselect();
}

static void set_window(int x0, int y0, int x1, int y1) {
    uint8_t buf[4];
    buf[0] = (uint8_t)((x0 + LCD_XSTART) >> 8); buf[1] = (uint8_t)(x0 + LCD_XSTART);
    buf[2] = (uint8_t)((x1 + LCD_XSTART) >> 8); buf[3] = (uint8_t)(x1 + LCD_XSTART);
    write_cmd_data(ST7789_CASET, buf, 4);
    buf[0] = (uint8_t)((y0 + LCD_YSTART) >> 8); buf[1] = (uint8_t)(y0 + LCD_YSTART);
    buf[2] = (uint8_t)((y1 + LCD_YSTART) >> 8); buf[3] = (uint8_t)(y1 + LCD_YSTART);
    write_cmd_data(ST7789_RASET, buf, 4);
    write_cmd(ST7789_RAMWR);
}

void st7789_init() {
    // TODO: 配置 SPI1，配置 GPIO，执行初始化序列
    spi_init(LCD_SPI_PORT, LCD_BAUDRATE);
    spi_set_format(LCD_SPI_PORT, 8, SPI_CPOL_1, SPI_CPHA_1, SPI_MSB_FIRST);
    gpio_set_function(LCD_PIN_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(LCD_PIN_MOSI, GPIO_FUNC_SPI);

    gpio_init(LCD_PIN_CS);  gpio_set_dir(LCD_PIN_CS,  GPIO_OUT); gpio_put(LCD_PIN_CS,  1);
    gpio_init(LCD_PIN_DC);  gpio_set_dir(LCD_PIN_DC,  GPIO_OUT); gpio_put(LCD_PIN_DC,  1);
    gpio_init(LCD_PIN_RST); gpio_set_dir(LCD_PIN_RST, GPIO_OUT); gpio_put(LCD_PIN_RST, 1);
    gpio_init(LCD_PIN_BL);  gpio_set_dir(LCD_PIN_BL,  GPIO_OUT); gpio_put(LCD_PIN_BL,  0);

    // 硬件复位
    gpio_put(LCD_PIN_RST, 1); sleep_ms(50);
    gpio_put(LCD_PIN_RST, 0); sleep_ms(50);
    gpio_put(LCD_PIN_RST, 1); sleep_ms(150);

    // 软件复位
    write_cmd(ST7789_SWRESET); sleep_ms(150);
    write_cmd(ST7789_SLPOUT);

    // 颜色模式：65K / 16bit
    uint8_t colmod = COLMOD_65K_16;
    write_cmd_data(ST7789_COLMOD, &colmod, 1); sleep_ms(50);

    // 旋转 rotation=3
    uint8_t madctl = MADCTL_ROT3;
    write_cmd_data(ST7789_MADCTL, &madctl, 1);

    write_cmd(ST7789_INVON);  sleep_ms(10);
    write_cmd(ST7789_NORON);  sleep_ms(10);

    gpio_put(LCD_PIN_BL, 1);    // 背光开
    write_cmd(ST7789_DISPON); sleep_ms(500);
}

void st7789_blit(const uint8_t *buf, int x, int y, int w, int h) {
    set_window(x, y, x + w - 1, y + h - 1);
    cs_select();
    dc_data();
    spi_write_blocking(LCD_SPI_PORT, buf, (size_t)(w * h * 2));
    cs_deselect();
}

void st7789_fill_rect(int x, int y, int w, int h, uint16_t color) {
    set_window(x, y, x + w - 1, y + h - 1);
    uint8_t hi = (uint8_t)(color >> 8);
    uint8_t lo = (uint8_t)(color & 0xFF);
    cs_select();
    dc_data();
    for (int i = 0; i < w * h; i++) {
        spi_write_blocking(LCD_SPI_PORT, &hi, 1);
        spi_write_blocking(LCD_SPI_PORT, &lo, 1);
    }
    cs_deselect();
}

void st7789_fill_screen(uint16_t color) {
    st7789_fill_rect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}
