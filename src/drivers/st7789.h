// st7789.h
// 对应 Python: st7789_lcd.py
// 职责: ST7789 LCD 驱动（SPI1，320×240，rotation=3）
//   引脚: SCK=GPIO10, MOSI=GPIO11, CS=GPIO15, DC=GPIO14, RST=GPIO12, BL=GPIO13

#pragma once

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <stdint.h>
#include <stddef.h>

// ----- 硬件引脚定义 -----
#define LCD_SPI_PORT    spi1
#define LCD_BAUDRATE    40000000u   // 40 MHz
#define LCD_PIN_SCK     10
#define LCD_PIN_MOSI    11
#define LCD_PIN_CS      15
#define LCD_PIN_DC      14
#define LCD_PIN_RST     12
#define LCD_PIN_BL      13

// ----- 屏幕尺寸（rotation=3: 宽320, 高240，横屏）-----
#define LCD_WIDTH       320
#define LCD_HEIGHT      240
#define LCD_ROTATION    3
#define LCD_XSTART      0       // X 偏移
#define LCD_YSTART      0       // Y 偏移

// ----- RGB565 颜色常量 -----
#define COLOR_BLACK     0x0000u
#define COLOR_WHITE     0xFFFFu
#define COLOR_RED       0xF800u
#define COLOR_GREEN     0x07E0u
#define COLOR_BLUE      0x001Fu
#define COLOR_CYAN      0x07FFu
#define COLOR_MAGENTA   0xF81Fu
#define COLOR_YELLOW    0xFFE0u
#define COLOR_BG_LARGE  0xDFB9u  // is_big_lcd=1 背景色（米黄色）
#define COLOR_FG        0x001Fu  // 前景色（蓝色）

// ----- 公开接口 -----

// 初始化 SPI 和 ST7789（含硬件复位、软件复位、旋转设置）
void st7789_init();

// 将 RGB565 数据缓冲区 blit 到屏幕指定区域
void st7789_blit(const uint8_t *buf, int x, int y, int w, int h);

// 填充矩形区域为单色（RGB565）
void st7789_fill_rect(int x, int y, int w, int h, uint16_t color);

// 填充全屏为单色
void st7789_fill_screen(uint16_t color);
