// wind_adc.cpp
// 职责: 风速脉冲计数测量实现（参考 omron_read() 实现方式）

#include "wind_adc.h"
#include "sys_data.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include <string.h>
#include <math.h>
#include <cstdio>

static volatile uint32_t s_pulse_count   = 0;
static uint32_t          s_calc_start_ms = 0;

static float s_wind_buf[WIND_COL_DUTY];
static int   s_col    = 0;
static bool  s_filled = false;

static void wind_pulse_handler(uint gpio, uint32_t events) {
    if (gpio == WIND_PULSE_GPIO) {
        s_pulse_count++;
    }
}

void wind_adc_init() {
    gpio_init(WIND_PULSE_GPIO);
    gpio_set_dir(WIND_PULSE_GPIO, GPIO_IN);
    gpio_pull_up(WIND_PULSE_GPIO);
    gpio_set_irq_enabled_with_callback(
        WIND_PULSE_GPIO,
        GPIO_IRQ_EDGE_RISE,
        true,
        &wind_pulse_handler
    );
}

void wind_adc_read() {
    uint32_t now = to_ms_since_boot(get_absolute_time());

    // 首次调用，记录开始时间
    if (s_calc_start_ms == 0) {
        s_calc_start_ms = now;
        return;
    }

    // 检查采样窗口是否已满
    uint32_t elapsed_raw = now - s_calc_start_ms;
    if (elapsed_raw < WIND_SAMPLE_MS) {
        return;
    }

    // 原子读取并清零脉冲计数
    uint32_t pulses  = s_pulse_count;
    s_pulse_count    = 0;
    s_calc_start_ms  = now;

    float elapsed = (float)elapsed_raw / 1000.0f;
    float wind    = 0.0f;
    if (elapsed > 0.0f && pulses > 0) {
        float frequency = (float)pulses / elapsed;
        // v(m/s) = frequency × (π × D_cm / 100) / PPR
        wind = frequency * (3.1415f * (WIND_ROTOR_D / 100.0f)) / (float)WIND_PPR;
    }
    printf("wind: pulses=%lu elapsed=%.3f wind=%.4f\n",
           (unsigned long)pulses, elapsed, wind);

    // 移动平均缓冲（与 omron_read 逻辑一致）
    if (!s_filled || s_wind_buf[s_col] == 0.0f) {
        s_wind_buf[s_col] = wind;
        g_sys.adc.wind    = wind;
    } else if (wind < 0.02f) {
        memset(s_wind_buf, 0, sizeof(s_wind_buf));
        g_sys.adc.wind = 0.0f;
    } else {
        s_wind_buf[s_col] = wind;
        float sum = 0.0f;
        for (int i = 0; i < WIND_COL_DUTY; i++) sum += s_wind_buf[i];
        g_sys.adc.wind = sum / (float)WIND_COL_DUTY;
    }

    if (++s_col >= WIND_COL_DUTY) {
        s_col    = 0;
        s_filled = true;
    }
}
