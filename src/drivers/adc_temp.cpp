// adc_temp.cpp
// 对应 Python: ADC.py + sensor_temp.py
// 职责: PT1000 + 内置温度传感器 ADC 读取实现

#include "adc_temp.h"
#include "sys_data.h"
#include "hardware/adc.h"
#include "hardware/gpio.h"
#include <math.h>
#include <string.h>

// 30 点均值缓冲（对应 Python init_col_duty=30）
#define COL_DUTY    30

static float  s_temp_buf[COL_DUTY];
static int    s_col     = 0;
static bool   s_filled  = false;

void adc_temp_init() {
    adc_init();
    adc_gpio_init(ADC_GPIO_PT1000);  // GPIO27 → ADC3
    adc_gpio_init(ADC_GPIO_WIND);    // GPIO28 → ADC2（wind_adc 共用初始化）
    adc_set_temp_sensor_enabled(true); // 内置温度传感器 ADC4
}

void sensor_temp_read() {
    adc_select_input(ADC_CH_SENSOR_TEMP);
    uint16_t raw = adc_read();
    float voltage = (float)raw * (3.3f / 65535.0f);
    // RP2040 datasheet: T = 27 - (V - 0.706) / 0.001721
    g_sys.adc.sensortemp = 27.0f - (voltage - 0.706f) / 0.001721f;
}

float temperature_from_resistance(float resistance) {
    // IEC 60751: R = R0*(1 + A*t + B*t^2)  =>  B*t^2 + A*t + (1 - R/R0) = 0
    float c = 1.0f - resistance / PT1000_R0;
    float disc = PT1000_A * PT1000_A - 4.0f * PT1000_B * c;
    if (disc < 0.0f) disc = 0.0f;
    // 含 a/b 校准系数（对应 Python: a * (-A + sqrt(disc)) / (2*B) + b）
    float t_raw = (-PT1000_A + sqrtf(disc)) / (2.0f * PT1000_B);
    return g_sys.temp_ab.a * t_raw + g_sys.temp_ab.b;
}

float adc_pt1000_single() {
    adc_select_input(ADC_CH_PT1000);
    uint16_t raw = adc_read();
    float factor  = (float)raw / 65535.0f;
    float r_pt    = PT1000_R_REF * factor / (1.0f - factor + 1e-9f);
    return temperature_from_resistance(r_pt);
}

void adc_pt1000_read() {
    float t = adc_pt1000_single();

    if (!s_filled) {
        // 缓冲未满，直接显示当前值
        s_temp_buf[s_col] = t;
        g_sys.adc.temp = t;
    } else {
        s_temp_buf[s_col] = t;
        float sum = 0.0f;
        for (int i = 0; i < COL_DUTY; i++) sum += s_temp_buf[i];
        g_sys.adc.temp = sum / (float)COL_DUTY;
    }

    if (++s_col >= COL_DUTY) {
        s_col    = 0;
        s_filled = true;
    }
}
