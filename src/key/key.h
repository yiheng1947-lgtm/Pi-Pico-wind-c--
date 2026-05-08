// key.h
// 对应 Python: KEY.py
// 职责: 按键 GPIO 初始化、扫描（key_scan）、事件处理（key_deal/homekey）
//
// 引脚分配:
//   KEY_A     = GPIO0  (PULL_UP, countmax=100, 长按~8s)
//   KEY_LEFT  = GPIO1  (PULL_UP, countmax=2)
//   KEY_UP    = GPIO2  (PULL_UP, countmax=2)
//   KEY_OK    = GPIO3  (PULL_UP, countmax=2)
//   KEY_DOWN  = GPIO4  (PULL_UP, countmax=2)
//   KEY_RIGHT = GPIO5  (PULL_UP, countmax=2)
//   KEY_B     = GPIO14 (PULL_UP, countmax=50, 长按~4s)
//   板载 LED  = CYW43 (每次 key_scan 翻转，心跳指示)
//
// 按键状态机: 0=idle, 1=按下中, 2=短按完成, 3=长按持续

#pragma once

#define KEY_GPIO_A      0
#define KEY_GPIO_LEFT   1
#define KEY_GPIO_UP     2
#define KEY_GPIO_OK     3
#define KEY_GPIO_DOWN   4
#define KEY_GPIO_RIGHT  5
#define KEY_GPIO_B      14

// 初始化所有按键 GPIO（PULL_UP 输入）
void key_init();

// 扫描所有按键电平并更新 g_sys.key 状态机
// 应由 80ms 定时器回调调用（对应 Python keyscan_timer_callback）
void key_scan();

// 根据当前页面分发按键事件
// 对应 Python key_deal()（当前只有 "home" 页面）
void key_deal();

// 首页按键逻辑（对应 Python homekey()）
void key_homekey();
