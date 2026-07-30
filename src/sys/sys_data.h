// sys_data.h
// 对应 Python: SYS.py
// 职责: 定义全局共享数据结构，替代 SYS.data 字典
//   双核通过 g_sys_mutex 互斥访问 g_sys

#pragma once

#include "pico/stdlib.h"
#include "pico/mutex.h"

// ----- 按键单个状态 -----
struct KeyState {
    int down;       // 当前电平（0=按下，1=释放，PULL_UP 逻辑）
    int count;      // 持续按下计数
    int countmax;   // 长按阈值
    int state;      // 0=idle, 1=按下中, 2=短按完成, 3=长按持续
};

// ----- 全部按键 -----
// GPIO 分配：A=0, LEFT=1, UP=2, OK=3, DOWN=4, RIGHT=5, B=14
struct KeyData {
    KeyState A;     // GPIO0,  countmax=100（长按~8s @80ms）
    KeyState B;     // GPIO14, countmax=50 （长按~4s @80ms）
    KeyState UP;    // GPIO2,  countmax=2
    KeyState DOWN;  // GPIO4,  countmax=2
    KeyState OK;    // GPIO3,  countmax=2
    KeyState LEFT;  // GPIO1,  countmax=2
    KeyState RIGHT; // GPIO5,  countmax=2
};

// ----- ADC / 传感器测量值 -----
struct AdcData {
    float speed;        // Mode2: OMRON 线速度 (m/s)
    float display_speed;
    float sensortemp;   // 所有模式: RP2040 内置温度传感器 (°C)
    float wind;         // Mode3: 风速 (m/s)
    float temp;         // Mode1: PT1000 温度 (°C)
};

// ----- 脉冲计数缓冲（OMRON）-----
struct SpeedData {
    int pul;
    int cal[10];
};

// ----- WiFi + TCP Socket 状态 -----
// state 字符串: "Waiting", "Online ", "Offline", "SendOK ", "SendErr",
//              "CorrErr", "MovOK! ", "Skipped", "ErrMov "
struct SocketData {
    int   is_sending;           // 1=触发发送流程，0=空闲
    int   is_correcting;        // 0=空闲, 1=等待工人确认, 2=发送修正
    bool  is_corrected;         // 工人决策（true=确认修正, false=跳过）
    float opc_temp;             // 服务器返回的参考值（对应 Python opc_temp）
    char  locked_position[16];  // 发送巡检时锁定的炉位字符串（如 "3-5"）
    int   server_index;         // 上次成功连接的服务器索引（多服务器轮询）
    char  state[16];
    char  ip[20];               // 本机 IP（DHCP 获取后填入）
    char  server[20];           // 目标服务器 IP（备用）
    int   timeout;
    int   sendflag;
    float value[5];             // 发送数据: [luwei, sensortemp, temp/speed/wind, ...]
};

// ----- WiFi 单条配置 -----
struct WifiProfile {
    char ssid[32];
    char password[32];
    bool use_static;
    char static_ip[20];
    char subnet[20];
    char gateway[20];
};

// ----- 服务器单条配置（对应 Python SERVER_PROFILES 列表条目）-----
struct ServerProfile {
    char name[32];
    char ip[32];
    int  port;
    int  timeout_ms;
};

// ----- HMI 页面状态 -----
struct HmiState {
    char page[16];  // "home"
    bool refresh;
};

// ----- PT1000 线性校准系数 y = a*x + b -----
struct TempAB {
    float a;    // 增益，默认 1.0
    float b;    // 偏置，默认 0.0
};

// =========================================================
// 全局系统数据（对应 SYS.py 的 data 字典）
// =========================================================
struct SysData {
    int         is_big_lcd;         // 0=小屏, 1=大屏（默认1）

    WifiProfile  wifi_profiles[4];   // 最多4条 WiFi 配置
    int          wifi_count;         // 有效条数

    ServerProfile server_profiles[3]; // 最多3台服务器（对应 Python SERVER_PROFILES）
    int           server_count;       // 有效条数
    int         mode;               // 工作模式: 1=温度, 2=线速, 3=风速

    int         luwei;              // 炉位号（1~828，百位=炉号，个位=位置）
    int         luwei_rack;         // 炉架号（1~N）
    int         luwei_slot;         // 炉位槽号（1~N）

    int         ip[4];              // 本机 IP（整型数组，备用）

    HmiState    hmi;                // 页面/刷新标志

    AdcData     adc;                // 传感器测量值

    SpeedData   speed;              // 速度脉冲缓冲

    SocketData  socket;             // WiFi/TCP 状态

    // PT1000 校准
    int         temp_modify;        // 0=正常显示, 1=进入校准模式
    TempAB      temp_ab;            // 校准系数
    char        temp_state[16];     // "Modify!" / "Save!!!"
    int         temp_show_refresh;  // 校准界面刷新标志

    // OMRON 校准
    int         omron_modify;       // 0=正常, 1=进入直径修改模式
    float       omron_d;            // 滚轮直径 (cm)，默认 6.40
    char        omron_state[16];    // "Modify!" / "Save!!!"
    int         omron_show_refresh; // 校准界面刷新标志

    KeyData     key;                // 按键状态
};

// ----- 全局实例与互斥锁（在 sys_data.cpp 中定义）-----
extern SysData  g_sys;
extern mutex_t  g_sys_mutex;

// 初始化 g_sys 默认值和互斥锁
void sys_data_init();
