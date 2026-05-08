// config.h
// 对应 Python: Config.py
// 职责: Flash 持久化配置（模式、PT1000 校准系数 a/b、OMRON 直径 D）
//   Python 版用 JSON 文件，C++ 版改用 Flash 末尾扇区存储定长结构体

#pragma once

#include "pico/stdlib.h"
#include "sys_data.h"

// 持久化配置结构体（写入 Flash 的内容）
struct AppConfig {
    uint32_t    magic;              // 0xA55A0002，用于判断 Flash 是否已初始化
    int         mode;               // 工作模式 1/2/3，默认 1
    float       a;                  // PT1000 增益校准，默认 1.0
    float       b;                  // PT1000 偏置校准，默认 0.0
    float       d;                  // OMRON 滚轮直径 (cm)，默认 6.40
    WifiProfile wifi_profiles[4];   // 最多4条 WiFi 配置
    int         wifi_count;         // 有效条数
};

// 初始化：从 Flash 加载配置并写入 g_sys，文件不存在则用默认值
void config_init();

// 从 Flash 加载配置（返回 false 表示 Flash 未初始化，使用默认值）
bool config_load(AppConfig *cfg);

// 将 cfg 写入 Flash
bool config_save(const AppConfig *cfg);

// 按键处理函数（对应 Config.py 的各 handle_key_* 函数）
void config_handle_key_a_modify();    // A 长按：循环切换 mode 1→2→3→1
void config_handle_key_a_save();      // A 长按后保存 mode 到 Flash
void config_handle_key_b_save_temp(); // OK 短按（Mode1 校准中）：保存 a/b
void config_handle_key_b_save_omron();// OK 短按（Mode2 校准中）：保存 D

// 配置保存函数
void config_save_mode();              // 保存 mode 到 Flash
void config_save_omron_d();           // 保存 omron_d 到 Flash

// 读取当前 mode 值
int  config_get_mode();
