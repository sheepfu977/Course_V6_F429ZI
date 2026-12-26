#include "stm32f4xx.h"
#include "meter.h"

// 保留原来的 MCUViewer 采样地址，读数由 meter.c 的中断更新。
volatile uint16_t adc_raw;

int main(void)
{
    meter_init();
    for (;;) {
        __NOP();  // TIM1 更新中断负责测量，主循环保持运行。
    }
}
