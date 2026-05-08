// hmi.h
// 对应 Python: HMI_lcd_new.py
// 职责: LCD 显示业务逻辑（炉位号、测量值、WiFi 状态、校准参数）
//   依赖 st7789.h（底层 blit）和 fonts.h（字库）

#pragma once

// LCD 显示布局常量（对应 Python 中的 gap_* 变量）
#define GAP_R           10      // 行间距 (2+8)
#define GAP_C           3       // 列间距
#define GAP_LU_X        31      // 炉位号原点 X (15+16)
#define GAP_LU_Y        38      // 炉位号原点 Y
#define GAP_DT_X        122     // 数据显示 X (110+12)
#define GAP_DW_X        239     // 单位显示 X (215+24)
#define GAP_DW_Y        38      // 单位显示 Y
#define GAP_C_WLAN      32      // WLAN 字体高度
#define GAP_E           16      // 英文字符宽度
#define GAP_C_NEW       56      // 汉字/数字字体高度

// 初始化 LCD，填充背景，显示静态标签（炉位号/温度/线速/风速 汉字）
// 对应 Python hmi_lcd_new.lcd_init(mode_value)
void hmi_lcd_init(int mode);

// 刷新数字区域（测量值 + 炉位号）
// 对应 Python digit_display(mode_value)
void hmi_digit_display(int mode);

// 刷新 WiFi/连接状态行（或校准状态）
// 对应 Python wlan_state_new(state)
void hmi_wlan_state(const char *state);

// 刷新 IP 行（或校准参数）
// 对应 Python show_ip()
void hmi_show_ip();
