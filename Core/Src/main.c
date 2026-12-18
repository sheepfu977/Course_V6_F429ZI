#include "stm32f4xx.h"
#include "board.h"
#include "meter.h"

volatile uint16_t adc_raw;

// TIM1 负责时间，TIM2 只数外部上升沿。每次中断先取计数快照。
void TIM1_UP_TIM10_IRQHandler(void)
{
    TIM1->SR = 0;
    uint32_t count = TIM2->CNT;
    int pressed = (GPIOC->IDR & (1U << 13)) != 0;
    adc_raw = read_pot();
    meter_tick(count, adc_raw, pressed);
    display_range(range_id);
}

int main(void)
{
    board_init();
    timers_start();
    for (;;) {
        __NOP();  // 保持运行，方便 MCUViewer 实时读数
    }
}

