#include "meter.h"

volatile uint32_t pulse_count, frequency_hz, window_ms, range_id;

static uint32_t select_window(uint16_t adc)
{
    if (adc < 1365U) return SHORT_MS;
    if (adc < 2730U) return MEDIUM_MS;
    return LONG_MS;
}

static uint32_t select_range(uint32_t hz)
{
    if (hz == 0) return 0;            // 本窗口无上升沿，三灯全灭
    if (hz < LOW_LIMIT) return 1;    // 绿
    if (hz < HIGH_LIMIT) return 2;   // 蓝
    return 3;                        // 红
}

void meter_tick(uint32_t count, uint16_t adc, int pressed)
{
    static uint32_t start, ticks, release_ticks;

    // B1 按下即清零，松开稳定 40 ms 后再开始完整的新窗口。
    if (pressed) release_ticks = TEST_HZ * 40U / 1000U;
    if (release_ticks) {
        if (!pressed) --release_ticks;
        pulse_count = frequency_hz = range_id = window_ms = 0;
        ticks = 0;
        return;
    }

    if (window_ms != 0 && ++ticks < TEST_HZ * window_ms / 1000U)
        return;

    if (window_ms != 0) {
        // 32 位无符号差值能跨越回卷，前提是一个窗口少于 2^32 个脉冲。
        pulse_count = count - start;
        frequency_hz = (uint32_t)((uint64_t)pulse_count * 1000U / window_ms);
        range_id = select_range(frequency_hz);
    }

    // 只在窗口边界接受电位器新值，避免测量中途改变分母。
    start = count;
    ticks = 0;
    window_ms = select_window(adc);
}

