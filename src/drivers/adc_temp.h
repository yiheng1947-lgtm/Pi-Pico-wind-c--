// adc_temp.h
// 对应 Python: ADC.py + sensor_temp.py
// 职责: PT1000 铂电阻温度测量（ADC GPIO27）+ RP2040 内置温度传感器（ADC GPIO4/CH4）

#pragma once

#include "pico/stdlib.h"

// ----- 引脚/通道 -----
#define ADC_CH_SENSOR_TEMP  4   // RP2040 内置温度传感器（ADC4）
#define ADC_CH_PT1000       3   // GPIO27 = ADC Channel 3
#define ADC_CH_WIND         2   // GPIO28 = ADC Channel 2（Mode3 风速ADC，wind_adc.cpp 也使用）
#define ADC_GPIO_PT1000     27
#define ADC_GPIO_WIND       28

// PT1000 参数
#define PT1000_R_REF        990.0f  // 分压参考电阻 (Ω)，ADC.py 中为 990
#define PT1000_R0           1000.0f // PT1000 在 0°C 的标称阻值
#define PT1000_A            3.9083e-3f
#define PT1000_B            (-5.775e-7f)

// ----- 公开接口 -----

// 初始化 ADC 硬件（调用 adc_init，配置相关 GPIO）
void adc_temp_init();

// 读取 RP2040 内置温度传感器，结果写入 g_sys.adc.sensortemp
void sensor_temp_read();

// 读取 PT1000 并经 IEC60751 计算温度，结果写入 g_sys.adc.temp
// 内部维护 30 点滑动均值缓冲（对应 init_col_duty=30）
void adc_pt1000_read();

// 单次读取 PT1000 原始温度（不写 g_sys，供均值模块调用）
float adc_pt1000_single();

// 根据 PT1000 阻值计算温度（IEC 60751 二次方程，含 a/b 校准）
float temperature_from_resistance(float resistance);
