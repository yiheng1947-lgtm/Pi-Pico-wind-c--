// wind_adc.h
// 对应 Python: wind_adc.py
// 职责: 风速 ADC 测量（Mode 3 当前激活方式）
//   GPIO28（ADC Channel 2）读取模拟风速传感器，30 点均值
//   换算公式: v = 30.0 × (raw - 13475) / (65535 - 13475)，<0.02 归零

#pragma once

#define WIND_ADC_CH         2       // GPIO28 = ADC Channel 2
#define WIND_ADC_GPIO       28
#define WIND_COL_DUTY       30      // 均值点数

// 读取一次风速 ADC，更新 30 点均值缓冲，结果写入 g_sys.adc.wind
void wind_adc_read();
