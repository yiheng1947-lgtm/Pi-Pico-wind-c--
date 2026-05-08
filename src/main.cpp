// main.cpp
// 对应 Python: main.py
// 职责: 程序入口，初始化所有模块，启动双核任务
//   Core0: WiFi 连接/TCP 数据发送，按键扫描定时器（repeating_timer，80ms）
//   Core1: 传感器采集 + LCD 数字刷新

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/mutex.h"
#include "pico/cyw43_arch.h"
#include <cstdio>

#include "sys_data.h"
#include "config.h"
#include "sensors.h"
#include "hmi.h"
#include "key.h"
#include "socket_client.h"

// Core1 入口：传感器读取 + 显示刷新（对应 core1_task）
static void core1_entry() {
    printf("core1_entry started\n");

    while (true) {
        mutex_enter_blocking(&g_sys_mutex);
        int mode = g_sys.mode;
        mutex_exit(&g_sys_mutex);

        sensors_read(mode);
        hmi_digit_display(mode);
        sleep_ms(30);
    }
}

// repeating_timer 回调：按键扫描（对应 keyscan_timer_callback，80ms）
static bool key_timer_callback(struct repeating_timer *t) {
    (void)t;
    key_scan();
    key_deal();
    return true;
}

int main() {
    stdio_init_all();

    // 等待串口连接
    uint32_t t = time_us_32();
    while (!stdio_usb_connected() && (time_us_32() - t) < 10000000) {
        sleep_ms(100);
    }
    sleep_ms(500);
    printf("=== BOOT START ===\n");

    // 1. 初始化全局数据与配置
    printf("SYS init start\n");
    sys_data_init();
    config_init();
    printf("SYS init done\n");

    // 2. 读取模式并初始化 LCD
    printf("HMI init start\n");
    hmi_lcd_init(g_sys.mode);
    printf("HMI init done\n");

    // 3. 传感器初始化
    printf("Sensors init start\n");
    sensors_init();
    printf("Sensors init done\n");

    // 4b. 按键初始化
    printf("Key init start\n");
    key_init();
    printf("Key init done\n");

    // 4c. 初始化 CYW43 WiFi 架构
    printf("CYW43 init start\n");
    if (cyw43_arch_init()) {
        printf("CYW43 init FAILED\n");
        // 继续运行但 WiFi 不可用
    } else {
        printf("CYW43 init done\n");
    }

    // 5. 启动 Core1
    printf("Core1 launch\n");
    multicore_launch_core1(core1_entry);

    // 6. 启动按键定时器（80ms PERIODIC，对应 Timer(period=80)）
    printf("Key timer start\n");
    struct repeating_timer key_timer;
    bool timer_ok = add_repeating_timer_ms(-80, key_timer_callback, NULL, &key_timer);
    printf("Timer add result: %d\n", timer_ok);

    // 等待 core1 稳定运行，用户能看到屏幕显示
    sleep_ms(500);

    // 7. WiFi 连接（逐个尝试 wifi_profiles，每条 5s 超时）
    printf("WiFi connect start\n");
    bool wifi_connected = socket_connect_wifi_multi();
    printf("WiFi result: %d\n", (int)wifi_connected);

    // WiFi 连接后重新启动按键定时器（CYW43 会停掉 repeating_timer）
    cancel_repeating_timer(&key_timer);
    add_repeating_timer_ms(-80, key_timer_callback, NULL, &key_timer);
    printf("Key timer restarted\n");

    // 8. Core0 主循环：检查发送标志 + TCP 发送
    printf("Enter main loop\n");

    while (true) {
        // 检查发送标志
        mutex_enter_blocking(&g_sys_mutex);
        int is_sending = g_sys.socket.is_sending;
        mutex_exit(&g_sys_mutex);

        // if (is_sending == 1) {
        //     socket_send_data();
        // }

        // 巡检发送流程
        if (g_sys.socket.is_sending == 1) {
            socket_send_inspection();
        } else if (g_sys.socket.is_correcting == 2) {
            socket_send_correction();
        }

        sleep_ms(10);
    }

    return 0;
}
