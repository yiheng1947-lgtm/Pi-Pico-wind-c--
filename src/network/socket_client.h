// socket_client.h
// 对应 Python: SocketClinet.py
// 职责: WiFi 连接（CYW43 / lwIP）+ TCP 数据发送
//   使用 pico_cyw43_arch_lwip_threadsafe_background + lwIP RAW TCP API
//   发送格式: 5个 float，大端序（struct.pack('>f', ...) × 5 = 20字节）
//   服务器: 47.96.185.149:4321（对应 Python socket_send 中的 new_ip）

#pragma once

#include "pico/stdlib.h"

// WiFi 连接超时（秒），对应 Python timeout=10
#define WIFI_TIMEOUT_S  5

// 连接目标 WiFi（单条）
bool socket_connect_wifi(const char *ssid, const char *password);

// 逐个尝试 g_sys.wifi_profiles[0..wifi_count-1]，任一成功即返回 true
bool socket_connect_wifi_multi();

// 将 g_sys.socket.value[5] 打包为 5×float 大端序并通过 TCP 发送到服务器
// 成功: g_sys.socket.state = "SendOK ", is_sending = 0
// 失败: g_sys.socket.state = "SendErr", is_sending = 0
void socket_send_data();

// 发送巡检 JSON 到服务器并等待响应
// 成功: opc_temp 存入 g_sys.socket.opc_temp, is_correcting=1, state="SendOK "
// 失败: state="SendErr", is_sending=0
bool socket_send_inspection();

// 发送校正数据 JSON 到服务器
// 成功: state="MovOK! " 或 "Skipped", is_correcting=0, 延时后 state="Online "
// 失败: state="CorrErr", is_correcting=0, 延时后 state="Online "
void socket_send_correction();

// lwIP TCP 回调（内部使用，在此声明供 .cpp 注册）
// 不需要在外部调用
