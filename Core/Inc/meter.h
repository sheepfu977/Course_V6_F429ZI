#pragma once
#include <stdint.h>

// TEST_HZ 是上电默认值。运行时 TIM1 的输出频率和中断频率均为 test_hz。
extern volatile uint32_t test_hz;
#define TEST_HZ 500U                 // 可改为 50、500 或 2000
#define LOW_LIMIT  100U             // 低频与中频的分界，单位 Hz
#define HIGH_LIMIT 1000U            // 中频与高频的分界，单位 Hz
#define SHORT_MS 100U
#define MEDIUM_MS 500U
#define LONG_MS 1000U
#if TEST_HZ != 50 && TEST_HZ != 500 && TEST_HZ != 2000
#error Choose 50, 500 or 2000 Hz
#endif

// 供 MCUViewer 直接读取。window_ms 是当前窗口，其余是上次完成的结果。
extern volatile uint16_t adc_raw;
extern volatile uint32_t pulse_count, frequency_hz, window_ms, range_id;
void meter_init(void);
void meter_tick(uint32_t count, uint16_t adc, int pressed);
