// sensors.h
// 对应 Python: sensors.py
// 职责: 传感器调度层，根据 mode 选择相应传感器模块
//   每次 read 均先调用内置温度传感器，再按 mode 调用对应模块

#pragma once

// 初始化所有传感器（对应 sensors.init()）
// 包括: omron_init()，adc_temp_init()
void sensors_init();

// 按 mode 读取对应传感器（对应 sensors.read(mode_value)）
//   mode=1: adc_pt1000_read()  + sensor_temp_read()
//   mode=2: omron_read()       + sensor_temp_read()
//   mode=3: wind_adc_read()    + sensor_temp_read()
void sensors_read(int mode);
