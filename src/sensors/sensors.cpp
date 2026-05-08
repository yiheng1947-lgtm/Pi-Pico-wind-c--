// sensors.cpp
// 对应 Python: sensors.py
// 职责: 传感器调度实现

#include "sensors.h"
#include "adc_temp.h"
#include "omron.h"
#include "wind_adc.h"
#include "pico/stdlib.h"
#include <cstdio>

void sensors_init() {
    adc_temp_init();
    omron_init();
    // wind_adc 使用 ADC GPIO28，已在 adc_temp_init 中初始化
}

void sensors_read(int mode) {
    printf("sensors_read: mode=%d\n", mode);
    printf("calling sensor_temp_read\n");
    sensor_temp_read();
    printf("sensor_temp_read done\n");

    if (mode == 1) {
        printf("calling adc_pt1000_read\n");
        adc_pt1000_read();
        printf("adc_pt1000_read done\n");
        sleep_ms(30);
    } else if (mode == 2) {
        printf("calling omron_read\n");
        omron_read();
        printf("omron_read done\n");
    } else if (mode == 3) {
        printf("calling wind_adc_read\n");
        wind_adc_read();
        printf("wind_adc_read done\n");
        sleep_ms(30);
    }
    printf("sensors_read done\n");
}
