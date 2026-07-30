// omron.cpp
// 对应 Python: omron.py
// 职责: OMRON 光电传感器线速度测量实现

#include "omron.h"
#include "sys_data.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include <string.h>
#include <math.h>
#include <cstdio>

static volatile uint32_t s_pulse_count = 0;
static uint32_t s_last_time_ms = 0;
static uint32_t s_calc_start_ms = 0;
static float s_last_display_speed = 0.0f;

static float  s_speed_buf[OMRON_COL_DUTY];
static int    s_col     = 0;
static bool   s_filled  = false;

void omron_pulse_handler(uint gpio, uint32_t events) 
{
    if (gpio == OMRON_SENSOR_PIN) 
    {
        s_pulse_count++;
    }
}

void omron_init() {
    gpio_init(OMRON_SENSOR_PIN);
    gpio_set_dir(OMRON_SENSOR_PIN, GPIO_IN);
    gpio_pull_up(OMRON_SENSOR_PIN);
    gpio_set_irq_enabled_with_callback(OMRON_SENSOR_PIN,
                                       GPIO_IRQ_EDGE_RISE,
                                       true,
                                       omron_pulse_handler);
    s_last_time_ms = to_ms_since_boot(get_absolute_time());
}

// 单次计算线速度（对应 Python omron_speed()）
static float omron_speed_once() {
    sleep_ms((uint32_t)(OMRON_CALC_INTERVAL * 1000.0f));
    printf("omron_speed_once: after sleep\n");
    uint32_t now      = to_ms_since_boot(get_absolute_time());
    uint32_t elapsed_raw = now - s_last_time_ms;
    // elapsed_raw 单位为 ms，除以 1000 得到秒
    float elapsed = (float)elapsed_raw / 1000.0f;
    float speed   = 0.0f;
    if (elapsed > 0.0f) {
        uint32_t pulses = s_pulse_count;
        s_pulse_count   = 0;
        s_last_time_ms  = now;
        float freq    = (float)pulses / elapsed;
        float rpm     = (freq / (float)OMRON_PPR) * 60.0f;
        // v = D(cm) × π × rpm / 60 / 100 → m/s
        float pi      = 3.1415f;
        speed = (g_sys.omron_d * pi * rpm) / 100.0f;
        printf("omron: pulses=%lu elapsed=%.3f speed=%.4f\n",
               (unsigned long)pulses, elapsed, speed);
    }
    return speed;
}

void omron_read() {
    uint32_t now = to_ms_since_boot(get_absolute_time());

    // 首次调用，记录开始时间
    if (s_calc_start_ms == 0) {
        s_calc_start_ms = now;
        return;
    }

    // 检查是否经过 80ms
    uint32_t elapsed_raw = now - s_calc_start_ms;
    if (elapsed_raw < 80) {
        return;  // 还没到 80ms，直接返回
    }

    // 已经经过 80ms，计算速度
    float elapsed = (float)elapsed_raw / 1000.0f;
    uint32_t pulses = s_pulse_count;
    s_pulse_count = 0;
    s_calc_start_ms = now;

    float speed = 0.0f;
    if (elapsed > 0.0f && pulses > 0) {
        float freq = (float)pulses / elapsed;
        float rpm = (freq / (float)OMRON_PPR) * 60.0f;
        float pi = 3.1415f;
        speed = (g_sys.omron_d * pi * rpm) / 100.0f;
    }
    printf("omron: pulses=%lu elapsed=%.3f speed=%.4f\n",
           (unsigned long)pulses, elapsed, speed);

    // 移动平均缓冲
    if (!s_filled || s_speed_buf[s_col] == 0.0f) {
        s_speed_buf[s_col] = speed;
        g_sys.adc.speed    = speed;
    } else if (speed < 0.02f) {
        memset(s_speed_buf, 0, sizeof(s_speed_buf));
        g_sys.adc.speed = 0.0f;
    } else {
        s_speed_buf[s_col] = speed;
        float sum = 0.0f;
        for (int i = 0; i < OMRON_COL_DUTY; i++) sum += s_speed_buf[i];
        g_sys.adc.speed = sum / (float)OMRON_COL_DUTY;
    }

    if (++s_col >= OMRON_COL_DUTY) {
        s_col    = 0;
        s_filled = true;
    }

    if (fabsf(g_sys.adc.speed - s_last_display_speed) >= 0.1f) {
        s_last_display_speed = g_sys.adc.speed;
        g_sys.adc.display_speed = roundf(g_sys.adc.speed * 10.0f) / 10.0f;
    }
    // 否则 display_speed 保持不变
}
