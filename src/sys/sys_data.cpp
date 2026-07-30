// sys_data.cpp
// 对应 Python: SYS.py
// 职责: g_sys 全局实例定义及默认值初始化

#include "sys_data.h"
#include <string.h>
#include <stdio.h>

SysData g_sys;
mutex_t g_sys_mutex;

void sys_data_init() {
    mutex_init(&g_sys_mutex);
    memset(&g_sys, 0, sizeof(g_sys));

    g_sys.is_big_lcd = 1;

    // WiFi 配置硬编码初始化
    g_sys.wifi_count = 4;

    strncpy(g_sys.wifi_profiles[0].ssid, "wifi241", 32);
    strncpy(g_sys.wifi_profiles[0].password, "jushi241", 32);
    strncpy(g_sys.wifi_profiles[1].ssid, "bigdata", 32);
    strncpy(g_sys.wifi_profiles[1].password, "jushi203", 32);
    strncpy(g_sys.wifi_profiles[2].ssid, "HUARUIZIKONG", 32);
    strncpy(g_sys.wifi_profiles[2].password, "huaruizikong", 32);
    strncpy(g_sys.wifi_profiles[3].ssid, "vivo X200s", 32);
    strncpy(g_sys.wifi_profiles[3].password, "821402500", 32);

    // 服务器配置硬编码初始化
    g_sys.server_count = 2;
    strncpy(g_sys.server_profiles[0].name, "现场服务器", sizeof(g_sys.server_profiles[0].name));
    strncpy(g_sys.server_profiles[0].ip, "10.242.31.253", sizeof(g_sys.server_profiles[0].ip));
    g_sys.server_profiles[0].port = 8765;
    g_sys.server_profiles[0].timeout_ms = 8000;
    strncpy(g_sys.server_profiles[1].name, "测试服务器", sizeof(g_sys.server_profiles[1].name));
    strncpy(g_sys.server_profiles[1].ip, "10.6.101.209", sizeof(g_sys.server_profiles[1].ip));
    g_sys.server_profiles[1].port = 8765;
    g_sys.server_profiles[1].timeout_ms = 8000;

    g_sys.mode  = 2;
    g_sys.luwei = 1;
    g_sys.luwei_rack = 1;
    g_sys.luwei_slot = 1;

    g_sys.ip[0] = 192; g_sys.ip[1] = 168;
    g_sys.ip[2] = 1;   g_sys.ip[3] = 1;

    strncpy(g_sys.hmi.page, "home", sizeof(g_sys.hmi.page));
    g_sys.hmi.refresh = true;

    g_sys.adc.speed      = 22.22f;
    g_sys.adc.sensortemp = 21.7f;
    g_sys.adc.wind       = 33.33f;
    g_sys.adc.temp       = 11.11f;

    strncpy(g_sys.socket.state,  "Waiting",       sizeof(g_sys.socket.state));
    strncpy(g_sys.socket.ip,     "192.168.1.1",   sizeof(g_sys.socket.ip));
    strncpy(g_sys.socket.server, "47.96.185.149", sizeof(g_sys.socket.server));
    g_sys.socket.timeout    = 10;
    g_sys.socket.is_sending = 0;

    float init_vals[5] = {1111.1f, 22222.2f, 33333.3f, 44444.4f, 55555.5f};
    for (int i = 0; i < 5; i++) g_sys.socket.value[i] = init_vals[i];

    g_sys.temp_modify       = 0;
    g_sys.temp_ab.a         = 1.0f;
    g_sys.temp_ab.b         = 0.0f;
    strncpy(g_sys.temp_state, "Modify!", sizeof(g_sys.temp_state));
    g_sys.temp_show_refresh = 0;

    g_sys.omron_modify       = 0;
    g_sys.omron_d            = 6.40f;
    strncpy(g_sys.omron_state, "Modify!", sizeof(g_sys.omron_state));
    g_sys.omron_show_refresh = 0;

    // 按键 countmax
    g_sys.key.A.countmax     = 100;
    g_sys.key.B.countmax     = 50;
    g_sys.key.UP.countmax    = 2;
    g_sys.key.DOWN.countmax  = 2;
    g_sys.key.OK.countmax    = 2;
    g_sys.key.LEFT.countmax  = 2;
    g_sys.key.RIGHT.countmax = 2;

    printf("sys_data_init done: server_count=%d ip=%s\n",
           g_sys.server_count, g_sys.server_profiles[0].ip);
}
