// wind_adc.h
// 职责: 风速脉冲计数测量（Mode 3）
//   GPIO28 上升沿计数，采样窗口 500ms，结果写入 g_sys.adc.wind

#pragma once

#define WIND_PULSE_GPIO   22        // GP22 = AIN（原理图确认）        // GPIO28 脉冲输入
#define WIND_SAMPLE_MS    500       // 采样窗口 500ms
#define WIND_PPR          1         // 每转脉冲数（暂定1，待实测校准）
#define WIND_ROTOR_D      20.0f     // 风轮等效直径 cm（暂定，待校准）
#define WIND_COL_DUTY     30        // 移动平均点数

void wind_adc_init();
void wind_adc_read();
