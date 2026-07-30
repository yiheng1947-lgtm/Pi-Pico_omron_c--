// config.cpp
// 对应 Python: Config.py
// 职责: Flash 持久化配置读写实现（使用 Pico SDK hardware_flash）

#include "config.h"
#include "sys_data.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include <string.h>
#include <stdio.h>

// Flash 末尾扇区（Pico W Flash = 2MB，最后一扇区 offset = 2MB - 4KB）
#define FLASH_TARGET_OFFSET (2 * 1024 * 1024 - FLASH_SECTOR_SIZE)
#define CONFIG_MAGIC        0xA55A000AU

static AppConfig s_cfg;

bool config_load(AppConfig *cfg) {
    // TODO: 从 XIP_BASE + FLASH_TARGET_OFFSET 读取，校验 magic
    const uint8_t *flash_ptr = (const uint8_t *)(XIP_BASE + FLASH_TARGET_OFFSET);
    memcpy(cfg, flash_ptr, sizeof(AppConfig));
    return (cfg->magic == CONFIG_MAGIC);
}

bool config_save(const AppConfig *cfg) {
    // TODO: 关中断 → flash_range_erase → flash_range_program → 开中断
    (void)cfg;
    return false;
}

void config_init() {
    if (!config_load(&s_cfg)) {
        // Flash 未初始化，使用默认值
        s_cfg.magic = CONFIG_MAGIC;
        s_cfg.mode  = 2;
        s_cfg.a     = 1.0f;
        s_cfg.b     = 0.0f;
        s_cfg.d     = 6.35f;
        s_cfg.wifi_count = 4;

        // [0] wifi241 - 现场内网，静态IP
        strncpy(s_cfg.wifi_profiles[0].ssid,      "wifi241",       sizeof(s_cfg.wifi_profiles[0].ssid));
        strncpy(s_cfg.wifi_profiles[0].password,   "jushi241",      sizeof(s_cfg.wifi_profiles[0].password));
        s_cfg.wifi_profiles[0].use_static = true;
        strncpy(s_cfg.wifi_profiles[0].static_ip,  "10.242.33.101", sizeof(s_cfg.wifi_profiles[0].static_ip));
        strncpy(s_cfg.wifi_profiles[0].subnet,     "255.255.254.0", sizeof(s_cfg.wifi_profiles[0].subnet));
        strncpy(s_cfg.wifi_profiles[0].gateway,    "10.242.33.254", sizeof(s_cfg.wifi_profiles[0].gateway));

        // [1] bigdata - 现场内网，静态IP
        strncpy(s_cfg.wifi_profiles[1].ssid,      "bigdata",        sizeof(s_cfg.wifi_profiles[1].ssid));
        strncpy(s_cfg.wifi_profiles[1].password,   "jushi203",       sizeof(s_cfg.wifi_profiles[1].password));
        s_cfg.wifi_profiles[1].use_static = true;
        strncpy(s_cfg.wifi_profiles[1].static_ip,  "20.203.201.199", sizeof(s_cfg.wifi_profiles[1].static_ip));
        strncpy(s_cfg.wifi_profiles[1].subnet,     "255.255.254.0",  sizeof(s_cfg.wifi_profiles[1].subnet));
        strncpy(s_cfg.wifi_profiles[1].gateway,    "20.203.200.254", sizeof(s_cfg.wifi_profiles[1].gateway));

        // [2] HUARUIZIKONG - DHCP
        strncpy(s_cfg.wifi_profiles[2].ssid,      "HUARUIZIKONG",  sizeof(s_cfg.wifi_profiles[2].ssid));
        strncpy(s_cfg.wifi_profiles[2].password,   "huaruizikong",  sizeof(s_cfg.wifi_profiles[2].password));
        s_cfg.wifi_profiles[2].use_static = false;

        // [3] vivo X200s - DHCP（测试用）
        strncpy(s_cfg.wifi_profiles[3].ssid,      "vivo X200s",    sizeof(s_cfg.wifi_profiles[3].ssid));
        strncpy(s_cfg.wifi_profiles[3].password,   "821402500",     sizeof(s_cfg.wifi_profiles[3].password));
        s_cfg.wifi_profiles[3].use_static = false;
    }
    // 将配置同步到 g_sys
    g_sys.mode        = 2;  // 固定线速模式，不从Flash读取
    g_sys.temp_ab.a   = s_cfg.a;
    g_sys.temp_ab.b   = s_cfg.b;
    g_sys.omron_d     = s_cfg.d;
    g_sys.wifi_count  = s_cfg.wifi_count;
    memcpy(g_sys.wifi_profiles, s_cfg.wifi_profiles, sizeof(g_sys.wifi_profiles));

    // 服务器配置（固定，不存 Flash）
    g_sys.server_count = 3;

    strncpy(g_sys.server_profiles[0].name, "现场服务器",     sizeof(g_sys.server_profiles[0].name));
    strncpy(g_sys.server_profiles[0].ip,   "10.242.31.253",  sizeof(g_sys.server_profiles[0].ip));
    g_sys.server_profiles[0].port       = 8765;
    g_sys.server_profiles[0].timeout_ms = 3000;

    strncpy(g_sys.server_profiles[1].name, "现场测试服务器",  sizeof(g_sys.server_profiles[1].name));
    strncpy(g_sys.server_profiles[1].ip,   "20.203.200.251", sizeof(g_sys.server_profiles[1].ip));
    g_sys.server_profiles[1].port       = 8765;
    g_sys.server_profiles[1].timeout_ms = 3000;

    strncpy(g_sys.server_profiles[2].name, "电脑测试服务器",  sizeof(g_sys.server_profiles[2].name));
    strncpy(g_sys.server_profiles[2].ip,   "10.6.101.209",   sizeof(g_sys.server_profiles[2].ip));
    g_sys.server_profiles[2].port       = 8765;
    g_sys.server_profiles[2].timeout_ms = 3000;

    g_sys.socket.server_index = 0;
}

void config_handle_key_a_modify() {
    s_cfg.mode = (s_cfg.mode % 3) + 1;
    g_sys.mode = s_cfg.mode;
}

void config_handle_key_a_save() {
    config_save_mode();
    g_sys.key.A.count = 0;
}

void config_handle_key_b_save_temp() {
    s_cfg.a = g_sys.temp_ab.a;
    s_cfg.b = g_sys.temp_ab.b;
    // TODO: config_save(&s_cfg);
    strncpy(g_sys.temp_state, "Save!!!", sizeof(g_sys.temp_state));
    sleep_ms(1000);
    strncpy(g_sys.temp_state, "Modify!", sizeof(g_sys.temp_state));
}

void config_handle_key_b_save_omron() {
    s_cfg.d = g_sys.omron_d;
    // TODO: config_save(&s_cfg);
    strncpy(g_sys.omron_state, "Save!!!", sizeof(g_sys.omron_state));
    sleep_ms(1000);
    strncpy(g_sys.omron_state, "Modify!", sizeof(g_sys.omron_state));
}

void config_save_mode() {
    // 保存 mode 到 Flash
    // TODO: config_save(&s_cfg);
}

void config_save_omron_d() {
    // 保存 omron_d 到 Flash
    s_cfg.d = g_sys.omron_d;
    // TODO: config_save(&s_cfg);
}

int config_get_mode() {
    return s_cfg.mode;
}
