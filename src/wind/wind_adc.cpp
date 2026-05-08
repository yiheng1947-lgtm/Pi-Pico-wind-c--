// wind_adc.cpp
// 对应 Python: wind_adc.py
// 职责: 风速 ADC 测量实现（30点均值，<0.02 m/s 归零）

#include "wind_adc.h"
#include "sys_data.h"
#include "hardware/adc.h"
#include <string.h>

static float s_wind_buf[WIND_COL_DUTY];
static int   s_col    = 0;
static bool  s_filled = false;

// 单次风速换算（对应 Python wind_deal()）
static float wind_single() {
    adc_select_input(WIND_ADC_CH);
    uint16_t raw = adc_read();
    float v = 30.0f * ((float)raw - 13475.0f) / (65535.0f - 13475.0f);
    if (v < 0.02f) v = 0.0f;
    return v;
}

void wind_adc_read() {
    float v = wind_single();

    if (!s_filled || s_wind_buf[s_col] == 0.0f) {
        s_wind_buf[s_col] = v;
        g_sys.adc.wind    = v;
    } else if (v == 0.0f) {
        memset(s_wind_buf, 0, sizeof(s_wind_buf));
        g_sys.adc.wind = 0.0f;
    } else {
        s_wind_buf[s_col] = v;
        float sum = 0.0f;
        for (int i = 0; i < WIND_COL_DUTY; i++) sum += s_wind_buf[i];
        g_sys.adc.wind = sum / (float)WIND_COL_DUTY;
    }

    if (++s_col >= WIND_COL_DUTY) {
        s_col    = 0;
        s_filled = true;
    }
}
