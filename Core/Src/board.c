#include "stm32f4xx.h"
#include "board.h"
#include "meter.h"

#define GREEN (1U << 0)
#define BLUE  (1U << 7)
#define RED   (1U << 14)

void display_range(uint32_t range)
{
    static const uint32_t leds[] = {0, GREEN, BLUE, RED};
    uint32_t on = leds[range];
    GPIOB->BSRR = on | (((GREEN | BLUE | RED) & ~on) << 16);
}

void board_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN |
                    RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOEEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN | RCC_APB2ENR_TIM1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    (void)RCC->APB1ENR;

    // 板载三色指示灯分别接 PB0、PB7、PB14。B1 接 PC13，高电平有效。
    GPIOB->MODER = (GPIOB->MODER & ~((3U<<0)|(3U<<14)|(3U<<28))) |
                   (1U<<0) | (1U<<14) | (1U<<28);
    display_range(0);
    GPIOC->MODER &= ~(3U << 26);
    GPIOC->PUPDR = (GPIOC->PUPDR & ~(3U << 26)) | (2U << 26);

    // A0 / PA3：电位器中间脚，ADC1 通道 3，12 位单次转换。
    GPIOA->MODER |= 3U << 6;
    ADC1->SMPR2 = 7U << 9;           // 480 个 ADC 时钟，适合电位器
    ADC1->SQR3 = 3;
    ADC1->CR2 = ADC_CR2_ADON;
}

uint16_t read_pot(void)
{
    ADC1->CR2 |= ADC_CR2_SWSTART;
    while (!(ADC1->SR & ADC_SR_EOC)) {}
    return (uint16_t)ADC1->DR;
}

void timers_start(void)
{
    // D13 / PA5：AF1，TIM2_CH1 输入，内部下拉防止悬空计数。
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(15U << 20)) | (1U << 20);
    GPIOA->PUPDR = (GPIOA->PUPDR & ~(3U << 10)) | (2U << 10);
    GPIOA->MODER = (GPIOA->MODER & ~(3U << 10)) | (2U << 10);
    TIM2->ARR = UINT32_MAX;
    TIM2->CCMR1 = TIM_CCMR1_CC1S_0;  // 直接连接 TI1
    TIM2->CCER = TIM_CCER_CC1E;      // 上升沿
    TIM2->SMCR = (5U << 4) | 7U;    // TS=101 TI1FP1，SMS=111 外部时钟模式 1
    TIM2->CR1 = TIM_CR1_CEN;

    // D6 / PE9：AF1，TIM1_CH1 自测输出。复位后 HSI 和 APB 均为 16 MHz。
    GPIOE->AFR[1] = (GPIOE->AFR[1] & ~(15U << 4)) | (1U << 4);
    GPIOE->MODER = (GPIOE->MODER & ~(3U << 18)) | (2U << 18);
    TIM1->PSC = 16U - 1U;             // 计时单位 1 us
    TIM1->ARR = 1000000U / TEST_HZ - 1U;
    TIM1->CCR1 = (TIM1->ARR + 1U) / 2U;
    TIM1->CCMR1 = 7U << 4;           // PWM2，上升沿在周期中点，避开窗口边界
    TIM1->CCER = TIM_CCER_CC1E;
    TIM1->BDTR = TIM_BDTR_MOE;
    TIM1->EGR = TIM_EGR_UG;
    TIM1->SR = 0;
    TIM1->DIER = TIM_DIER_UIE;
    NVIC_EnableIRQ(TIM1_UP_TIM10_IRQn);
    TIM1->CR1 = TIM_CR1_CEN;
}

