// omron.h
// 对应 Python: omron.py
// 职责: OMRON 光电传感器线速度测量
//   GPIO26 上升沿中断计脉冲，PPR=100，计算周期=80ms×10=0.8s（10点均值窗口）
//   线速度公式: v (m/s) = D × π × RPM / 60 / 100（cm→m）
//   D 可调，从 g_sys.omron_d 读取（默认 6.40 cm）

#pragma once

#include "pico/stdlib.h"

#define OMRON_SENSOR_PIN    26      // GPIO26，上升沿中断（Pico 2W: GP22 被 KEY_B 占用）
#define OMRON_PPR           100     // 每转脉冲数
#define OMRON_CALC_INTERVAL 0.08f   // 计算间隔（秒），对应 Python CALCULATION_INTERVAL
#define OMRON_COL_DUTY      30      // 均值点数（对应 Python init_col_duty=10）

// 初始化 GPIO22 中断（对应 omron.omron_init()）
void omron_init();

// 计算一次线速度并更新均值缓冲，结果写入 g_sys.adc.speed
// 对应 omron.read()（包含 10 点均值逻辑）
void omron_read();

// 中断处理函数（GPIO IRQ 回调，对应 pulse_handler）
void omron_pulse_handler(uint gpio, uint32_t events);
