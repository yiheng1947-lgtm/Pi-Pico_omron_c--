// hmi.cpp
// 对应 Python: HMI_lcd_new.py
// 职责: LCD 显示业务实现（字符/汉字渲染、布局、刷新逻辑）

#include "hmi.h"
#include "sys_data.h"
#include "st7789.h"
#include "fonts.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// ----- 内部工具 -----

// mono → RGB565 转换（对应 Python mono_to_rgb565，行主序，MSB 优先）
// src: 1bit/px 字模数据，glyph_w: 字模实际宽度，display_w/h: 显示尺寸
// fg/bg: 前景/背景 RGB565，dst: 输出缓冲区
static void mono_to_rgb565(const uint8_t *src, int glyph_w, int display_w, int display_h,
                            uint16_t fg, uint16_t bg, uint8_t *dst) {
    int bytes_per_row = (glyph_w + 7) / 8;
    for (int y = 0; y < display_h; y++) {
        for (int x = 0; x < display_w; x++) {
            int byte_idx = y * bytes_per_row + (x / 8);
            uint8_t mask = 0x80u >> (x % 8);
            uint16_t color = (src[byte_idx] & mask) ? fg : bg;
            int out_idx = (y * display_w + x) * 2;
            dst[out_idx] = (uint8_t)(color >> 8);
            dst[out_idx + 1] = (uint8_t)(color & 0xFF);
        }
    }
}

// 在 (x,y) 渲染单个字符（字模来自 fonts.h）
// ch: 字符，font_type: 字体类型（0=hanzi, 1=shuzi, 2=wlan）
// display_w/display_h: 显示尺寸，fg/bg: 颜色
static void draw_char(int x, int y, const char *ch, int font_type,
                      int display_w, int display_h, uint16_t fg, uint16_t bg) {
    // printf("draw_char: ch=%s font_type=%d w=%d h=%d x=%d y=%d\n",
    //        ch, font_type, display_w, display_h, x, y);
    const GlyphInfo *glyph = font_find(ch, font_type);
    // printf("font_find: %s\n", glyph ? "FOUND" : "NOT FOUND");
    if (!glyph) return;

    // 计算字模实际宽度（根据字体类型）
    int glyph_w;
    if (font_type == 0) {
        // hanzi: 48x56 字模
        glyph_w = GAP_C_NEW * 6 / 7;
    } else if (font_type == 1) {
        // shuzi: 24x56 字模
        glyph_w = GAP_C_NEW * 3 / 7;
    } else {
        // wlan: 字模固定16px宽
        glyph_w = 16;
    }

    // 分配 RGB565 缓冲区
    int buf_size = display_w * display_h * 2;
    uint8_t *rgb_buf = (uint8_t *)malloc(buf_size);
    if (!rgb_buf) return;

    // 转换并显示
    mono_to_rgb565(glyph->data, glyph_w, display_w, display_h, fg, bg, rgb_buf);
    st7789_blit(rgb_buf, x, y, display_w, display_h);

    free(rgb_buf);
}

// 渲染汉字字符串（每字符间距 = w - w/14）
static void draw_hanzi(const char *s, int x, int y, int char_w, int char_h,
                       uint16_t fg, uint16_t bg) {
    int gap = char_w - char_w / 14;
    for (int i = 0; s[i]; i++) {
        char ch[2] = {s[i], '\0'};
        draw_char(x + i * gap, y, ch, 0, char_w, char_h, fg, bg);
    }
}

// 按索引渲染单个汉字（避免 UTF-8 编码问题）
static void draw_hanzi_by_index(int idx, int x, int y, int char_w, int char_h,
                                uint16_t fg, uint16_t bg) {
    // printf("draw_hanzi_by_index: idx=%d x=%d y=%d w=%d h=%d\n", idx, x, y, char_w, char_h);
    const GlyphInfo *glyph = font_find_hanzi(idx);
    if (!glyph) {
        // printf("hanzi idx %d NOT FOUND\n", idx);
        return;
    }
    // printf("font_find_hanzi: FOUND\n");

    // 计算字模实际宽度：索引 0-5 是 48px，6-8 是 16px
    int glyph_w = (idx < 6) ? (GAP_C_NEW * 6 / 7) : 16;

    int buf_size = char_w * char_h * 2;
    uint8_t *buf = (uint8_t *)malloc(buf_size);
    if (!buf) return;

    mono_to_rgb565(glyph->data, glyph_w, char_w, char_h, fg, bg, buf);
    st7789_blit(buf, x, y, char_w, char_h);

    free(buf);
}

// 渲染数字字符串（每字符间距 = w - w/16）
static void draw_shuzi(const char *s, int x, int y, int char_w, int char_h,
                       uint16_t fg, uint16_t bg) {
    // printf("display_shuzi: str=%s x=%d y=%d w=%d h=%d\n", s, x, y, char_w, char_h);
    int gap = char_w - char_w / 16;
    for (int i = 0; s[i]; i++) {
        char ch[2] = {s[i], '\0'};
        // printf("lookup char: %c\n", ch[0]);
        draw_char(x + i * gap, y, ch, 1, char_w, char_h, fg, bg);
    }
}

// 渲染 WLAN 字符串（每字符间距 = 15px 或 10px）
static void draw_wlan(const char *s, int x, int y, int char_w, int char_h,
                      uint16_t fg, uint16_t bg) {
    int gap = (char_w == GAP_E) ? (char_w - char_w / 16) : char_w;
    for (int i = 0; s[i]; i++) {
        char ch[2] = {s[i], '\0'};
        draw_char(x + i * gap, y, ch, 2, char_w, char_h, fg, bg);
    }
}


// 右对齐填充空格到长度 l
static void str_pad_left(const char *src, int l, char *dst) {
    int len = (int)strlen(src);
    int pad = l - len;
    int i = 0;
    while (pad-- > 0) dst[i++] = ' ';
    while (*src) dst[i++] = *src++;
    dst[i] = '\0';
}

// ----- 公开实现 -----

void hmi_lcd_init(int mode) {
    uint16_t bg = (g_sys.is_big_lcd) ? COLOR_BG_LARGE : COLOR_WHITE;
    uint16_t fg = COLOR_FG;

    // 初始化 ST7789 LCD
    printf("HMI init start\n");
    st7789_init();
    printf("HMI init done\n");

    // 填充背景色
    st7789_fill_screen(bg);
    st7789_fill_rect(GAP_DW_X - 20, GAP_LU_Y, 120, GAP_C_NEW * 3, bg);

    // 渲染静态汉字标签
    // "炉位号:" 在 (31, 38)，字符宽 48px，步进 45px
    draw_hanzi_by_index(HANZI_LU, GAP_LU_X, GAP_LU_Y, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);
    draw_hanzi_by_index(HANZI_WEI, GAP_LU_X + 45, GAP_LU_Y, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);
    draw_hanzi_by_index(HANZI_HAO, GAP_LU_X + 90, GAP_LU_Y, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);
    draw_hanzi_by_index(HANZI_COLON, GAP_LU_X + 135, GAP_LU_Y, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);

    // 第二行标签：根据模式显示 "温度/℃" 或 "线速/m/s" 或 "风速/m/s"
    int y2 = GAP_LU_Y + GAP_C_NEW + GAP_C_NEW / 7;
    if (mode == 1) {
        // 温度模式（暂不支持"温"，使用"线速"代替演示）
        draw_hanzi_by_index(HANZI_XIAN, GAP_LU_X, y2, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);
        draw_hanzi_by_index(HANZI_SU, GAP_LU_X + 45, y2, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);
        draw_hanzi_by_index(HANZI_M, GAP_DW_X, y2, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);
    } else if (mode == 2) {
        // 线速模式
        // "线速" 宽度 48px，步进 45px
        draw_hanzi_by_index(HANZI_XIAN, GAP_LU_X, y2, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);
        draw_hanzi_by_index(HANZI_SU, GAP_LU_X + 45, y2, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);

        // "m/s" 在右侧��窄字符），宽度 16px，步进 15px
        st7789_fill_rect(GAP_DW_X - 10, y2, 90, GAP_C_NEW, bg);
        draw_hanzi_by_index(HANZI_M,     GAP_DW_X - 10, y2, GAP_C_NEW*2/7, GAP_C_NEW, fg, bg);
        draw_hanzi_by_index(HANZI_SLASH, GAP_DW_X + 5,  y2, GAP_C_NEW*2/7, GAP_C_NEW, fg, bg);
        draw_wlan("min", GAP_DW_X + 20, y2, GAP_E, GAP_C_WLAN, fg, bg);
        draw_wlan("   ", GAP_DW_X + 20 + 48, y2, GAP_E, GAP_C_WLAN, fg, bg);
    } else {
        // 风速模式，"风速" 宽度 48px，步进 45px
        draw_hanzi_by_index(HANZI_XIAN, GAP_LU_X, y2, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);
        draw_hanzi_by_index(HANZI_SU, GAP_LU_X + 45, y2, GAP_C_NEW * 6 / 7, GAP_C_NEW, fg, bg);
        // "m/s" 在右侧，宽度 16px，步进 15px
        draw_hanzi_by_index(HANZI_M, GAP_DW_X, y2, GAP_C_NEW * 2 / 7, GAP_C_NEW, fg, bg);
        draw_hanzi_by_index(HANZI_SLASH, GAP_DW_X + 15, y2, GAP_C_NEW * 2 / 7, GAP_C_NEW, fg, bg);
        draw_hanzi_by_index(HANZI_S, GAP_DW_X + 30, y2, GAP_C_NEW * 2 / 7, GAP_C_NEW, fg, bg);
    }
}

void hmi_digit_display(int mode) {
    // printf("digit_display: mode=%d speed=%.3f luwei=%d temp=%.1f wind=%.2f\n",
    //        mode, g_sys.adc.speed, g_sys.luwei, g_sys.adc.temp, g_sys.adc.wind);
    uint16_t fg = COLOR_FG;
    uint16_t bg = (g_sys.is_big_lcd) ? COLOR_BG_LARGE : COLOR_WHITE;
    char buf[16];

    // 炉位号（3位，前补零）- 使用 shuzi 字体，24px 宽，56px 高
    snprintf(buf, sizeof(buf), "%03d", g_sys.luwei);
    int luwei_x = GAP_DT_X + GAP_C_NEW + GAP_C_NEW * 2 / 7 - 2;  // 192
    draw_shuzi(buf, luwei_x, GAP_LU_Y, GAP_C_NEW * 3 / 7, GAP_C_NEW, fg, bg);

    // 测量值（5位，右对齐）- 使用 shuzi 字体，24px 宽
    int y2 = GAP_LU_Y + GAP_C_NEW + GAP_C_NEW / 7;  // 102
    if (mode == 1) {
        // 温度：格式 "XXX.X"
        char tmp[16], padded[16];
        snprintf(tmp, sizeof(tmp), "%.1f", g_sys.adc.temp);
        str_pad_left(tmp, 5, padded);
        draw_shuzi(padded, GAP_DT_X, y2, GAP_C_NEW * 3 / 7, GAP_C_NEW, fg, bg);
    } else if (mode == 2) {
        // 线速：格式 "XX.XX"
        char tmp[16], padded[16];
        snprintf(tmp, sizeof(tmp), "%.1f", g_sys.adc.display_speed);
        str_pad_left(tmp, 5, padded);
        draw_shuzi(padded, GAP_DT_X - 10, y2, GAP_C_NEW * 3 / 7, GAP_C_NEW, fg, bg);
    } else {
        // 风速：格式 "XX.XX"
        char tmp[16], padded[16];
        snprintf(tmp, sizeof(tmp), "%.2f", g_sys.adc.wind);
        str_pad_left(tmp, 5, padded);
        draw_shuzi(padded, GAP_DT_X, y2, GAP_C_NEW * 3 / 7, GAP_C_NEW, fg, bg);
    }

    // 刷新状态栏（WiFi 状态 + IP 地址）
    hmi_wlan_state(g_sys.socket.state);
    hmi_show_ip();
}

void hmi_wlan_state(const char *state) {
    uint16_t fg = COLOR_FG;
    uint16_t bg = (g_sys.is_big_lcd) ? COLOR_BG_LARGE : COLOR_WHITE;

    char s[16];
    strncpy(s, state, sizeof(s) - 1);
    s[sizeof(s) - 1] = '\0';
    int len = (int)strlen(s);
    while (len < 7) s[len++] = ' ';
    s[len] = '\0';

    // 位置：(31, 38 + 32 + 10 + 32 + 10 + 32 + 10) = (31, 164)
    int y_state = GAP_DW_Y + GAP_C_WLAN + GAP_R + GAP_C_WLAN + GAP_R + GAP_C_WLAN + GAP_R;

    // 校准模式优先显示校准状态
    if (g_sys.temp_modify == 1 && g_sys.mode == 1) {
        draw_wlan(g_sys.temp_state, GAP_LU_X, y_state, GAP_E, GAP_C_WLAN, fg, bg);
    } else if (g_sys.omron_modify == 1 && g_sys.mode == 2) {
        draw_wlan(g_sys.omron_state, GAP_LU_X, y_state, GAP_E, GAP_C_WLAN, fg, bg);
    } else {
        draw_wlan(s, GAP_LU_X, y_state, GAP_E, GAP_C_WLAN, fg, bg);
    }
}

void hmi_show_ip() {
    uint16_t fg = COLOR_FG;
    uint16_t bg = (g_sys.is_big_lcd) ? COLOR_BG_LARGE : COLOR_WHITE;

    char ip[20];
    strncpy(ip, g_sys.socket.ip, sizeof(ip) - 1);
    ip[sizeof(ip) - 1] = '\0';
    int len = (int)strlen(ip);
    while (len < 15) ip[len++] = ' ';
    ip[len] = '\0';

    // 位置：(122 + 3 + 16, 38 + 32 + 10 + 32 + 10 + 32 + 10) = (141, 164)
    int x_ip = GAP_DT_X + 3 + GAP_E;
    int y_ip = GAP_LU_Y + GAP_C_WLAN + GAP_R + GAP_C_WLAN + GAP_R + GAP_C_WLAN + GAP_R;

    // 根据状态决定显示内容
    if (g_sys.temp_modify == 1 && g_sys.mode == 1) {
        // 温度校准模式：显示 "k: XXX.XXX  b: XXX.X"
        if (g_sys.temp_show_refresh == 0) {
            // 清空区域
            char blank[16] = "               ";
            draw_wlan(blank, x_ip, y_ip, 10, GAP_C_WLAN, fg, bg);
            g_sys.temp_show_refresh = 1;
        } else {
            // 显示 k 值
            draw_wlan("k", x_ip, y_ip, GAP_E, GAP_C_WLAN, fg, bg);
            char k_str[16];
            snprintf(k_str, sizeof(k_str), "%.3f", g_sys.temp_ab.a);
            draw_wlan(k_str, GAP_DT_X + 3 + GAP_C_WLAN, y_ip, 10, GAP_C_WLAN, fg, bg);

            // 显示 b 值
            draw_wlan("b", GAP_DT_X + 3 + GAP_E + 3 + GAP_C_WLAN + 3 + GAP_C_WLAN + GAP_E / 2, y_ip,
                     GAP_E, GAP_C_WLAN, fg, bg);
            char b_str[16];
            snprintf(b_str, sizeof(b_str), "%.1f", g_sys.temp_ab.b);
            draw_wlan(b_str, GAP_DT_X + 3 + GAP_E / 2 + GAP_C_WLAN + 3 + GAP_C_WLAN + 3 + GAP_C_WLAN, y_ip,
                     10, GAP_C_WLAN, fg, bg);
        }
    } else if (g_sys.omron_modify == 1 && g_sys.mode == 2) {
        // 欧姆龙校准模式：显示 "d: XX.XX cm"
        if (g_sys.omron_show_refresh == 0) {
            char blank[16] = "               ";
            draw_wlan(blank, x_ip, y_ip, 10, GAP_C_WLAN, fg, bg);
            g_sys.omron_show_refresh = 1;
        } else {
            draw_wlan("d", x_ip, y_ip, GAP_E, GAP_C_WLAN, fg, bg);
            char d_str[16];
            snprintf(d_str, sizeof(d_str), "%.2f", g_sys.omron_d);
            draw_wlan(d_str, GAP_DT_X + 3 + GAP_C_WLAN + 3 + GAP_E, y_ip, 10, GAP_C_WLAN, fg, bg);
            draw_wlan("cm", GAP_DT_X + 3 + GAP_E + 3 + GAP_C_WLAN + 3 + GAP_C_WLAN + GAP_E / 2, y_ip,
                     GAP_E, GAP_C_WLAN, fg, bg);
        }
    } else if (strcmp(g_sys.socket.state, "Online ") == 0 ||
               strcmp(g_sys.socket.state, "SendOK ") == 0) {
        // 在线状态：显示 IP 地址
        draw_wlan(ip, x_ip, y_ip, 10, GAP_C_WLAN, fg, bg);
    } else {
        // 其他状态：清空 IP 区域
        char blank[16] = "               ";
        draw_wlan(blank, x_ip, y_ip, 10, GAP_C_WLAN, fg, bg);
    }
}
