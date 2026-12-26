#include "meter.h"
#ifdef STM32F429xx
#include "stm32f4xx.h"
#endif

// window_ms 是当前窗口的时长，脉冲数与频率来自刚结束的窗口。
// adc_raw 在 main.c 定义，供 MCUViewer 观察。
volatile uint32_t pulse_count, frequency_hz, window_ms, range_id;
volatile uint32_t test_hz = TEST_HZ;

static uint32_t start, ticks;  // 窗口起点的 TIM2 读数，已过的 TIM1 周期数

// 任务 1  外部脉冲计数 / Подсчёт импульсов
#ifdef STM32F429xx
static void counter_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    (void)RCC->APB1ENR;  // 读回时钟寄存器，再访问外设。

    // D13 / PA5：AF1，TIM2_CH1 输入，内部下拉防止悬空计数。
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(15U << 20)) | (1U << 20);
    GPIOA->PUPDR = (GPIOA->PUPDR & ~(3U << 10)) | (2U << 10);
    GPIOA->MODER = (GPIOA->MODER & ~(3U << 10)) | (2U << 10);
    TIM2->ARR = UINT32_MAX;
    TIM2->CCMR1 = TIM_CCMR1_CC1S_0;  // 直接连接 TI1
    TIM2->CCER = TIM_CCER_CC1E;      // 上升沿
    TIM2->SMCR = (5U << 4) | 7U;    // TS=101 TI1FP1，SMS=111 外部时钟模式 1
    TIM2->CR1 = TIM_CR1_CEN;
}

static uint32_t read_count(void)
{
    return TIM2->CNT;
}
#endif

// 任务 2  TIM1 形成测量窗口 / Окно измерения
#ifdef STM32F429xx
static void test_signal_start(uint32_t hz)
{
    // 停表后同时改周期和比较点。URS 防止软件更新 UG 产生额外计时中断。
    TIM1->CR1 = TIM_CR1_URS;
    TIM1->DIER = 0;
    TIM1->PSC = 16U - 1U;             // 计时单位 1 us
    TIM1->ARR = 1000000U / hz - 1U;
    TIM1->CCR1 = (TIM1->ARR + 1U) / 2U;
    TIM1->CCMR1 = 7U << 4;           // PWM2，上升沿在周期中点，避开窗口边界
    TIM1->CCER = TIM_CCER_CC1E;
    TIM1->BDTR = TIM_BDTR_MOE;
    TIM1->EGR = TIM_EGR_UG;
    TIM1->SR = 0;
    TIM1->DIER = TIM_DIER_UIE;
    TIM1->CR1 = TIM_CR1_URS | TIM_CR1_CEN;
}

static void timer_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;

    // D6 / PE9：AF1，TIM1_CH1 自测输出。复位后 HSI 和 APB 均为 16 MHz。
    GPIOE->AFR[1] = (GPIOE->AFR[1] & ~(15U << 4)) | (1U << 4);
    GPIOE->MODER = (GPIOE->MODER & ~(3U << 18)) | (2U << 18);
    test_signal_start(test_hz);
    NVIC_EnableIRQ(TIM1_UP_TIM10_IRQn);
}
#endif

static int window_elapsed(void)
{
    uint32_t periods = test_hz * window_ms / 1000U;
    return ++ticks >= periods;
}

// 任务 3  计算频率 / Вычисление частоты
static void calculate_frequency(uint32_t count)
{
    // 无符号差值能跨越回卷，前提是一个窗口少于 2^32 个脉冲。
    pulse_count = count - start;
    frequency_hz = (uint32_t)((uint64_t)pulse_count * 1000U / window_ms);
}

// 任务 4  电位器选择窗口 / Выбор окна потенциометром
#ifdef STM32F429xx
static void pot_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;  // PA3 与计数输入 PA5 共用 GPIOA。
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    (void)RCC->APB2ENR;

    // A0 / PA3：电位器中间脚，ADC1 通道 3，12 位单次转换。
    GPIOA->MODER |= 3U << 6;
    ADC1->SMPR2 = 7U << 9;           // 480 个 ADC 时钟，适合电位器
    ADC1->SQR3 = 3;
    ADC1->CR2 = ADC_CR2_ADON;
}

static uint16_t read_pot(void)
{
    ADC1->CR2 |= ADC_CR2_SWSTART;
    while (!(ADC1->SR & ADC_SR_EOC)) {}
    return (uint16_t)ADC1->DR;
}
#endif

static uint32_t select_window(uint16_t adc)
{
    if (adc < 1365U) return SHORT_MS;
    if (adc < 2730U) return MEDIUM_MS;
    return LONG_MS;
}

// 任务 5  LED 频率分档 / Индикация диапазона
static uint32_t select_range(uint32_t hz)
{
    if (hz == 0) return 0;            // 本窗口无上升沿，三灯全灭
    if (hz < LOW_LIMIT) return 1;    // 绿
    if (hz < HIGH_LIMIT) return 2;   // 蓝
    return 3;                        // 红
}

#ifdef STM32F429xx
#define GREEN (1U << 0)
#define BLUE  (1U << 7)
#define RED   (1U << 14)

static void display_range(uint32_t range)
{
    static const uint32_t leds[] = {0, GREEN, BLUE, RED};
    uint32_t on = leds[range];
    GPIOB->BSRR = on | (((GREEN | BLUE | RED) & ~on) << 16);
}

static void led_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    (void)RCC->AHB1ENR;

    GPIOB->MODER = (GPIOB->MODER & ~((3U<<0)|(3U<<14)|(3U<<28))) |
                   (1U<<0) | (1U<<14) | (1U<<28);
    display_range(0);
}
#endif

// 任务 6  B1 长按清零，短按切换测试频率 / Сброс кнопкой B1
#ifdef STM32F429xx
static void button_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;

    // PC13 下拉，按下时为高电平。
    GPIOC->MODER &= ~(3U << 26);
    GPIOC->PUPDR = (GPIOC->PUPDR & ~(3U << 26)) | (2U << 26);
}

static int button_pressed(void)
{
    return (GPIOC->IDR & (1U << 13)) != 0;
}
#endif

// 每个 TIM1 周期采样一次。仅在需要丢弃当前窗口时返回 1。
static int handle_button(int pressed)
{
    static uint32_t held, released;
    const uint32_t debounce = test_hz * 40U / 1000U;
    const uint32_t long_press = test_hz;  // 1 s

    if (pressed) {
        released = 0;
        if (held < long_press) ++held;
        return held == long_press;
    }
    if (held < debounce) {
        held = 0;
        return 0;
    }
    // 已确认按下，松手也必须稳定 40 ms，避免触点抖动造成多次切换。
    if (++released < debounce) return held == long_press;
    int short_press = held < long_press;
    held = released = 0;
    if (short_press) {
        if (test_hz == 500U) test_hz = 2000U;
        else if (test_hz == 2000U) test_hz = 50U;
        else test_hz = 500U;
    }
    return 1;
}

static void reset_measurement(void)
{
    pulse_count = frequency_hz = range_id = window_ms = 0;
    ticks = 0;
}

// 每次 TIM1 更新执行一次。主机测试也调用同一个函数。
void meter_tick(uint32_t count, uint16_t adc, int pressed)
{
    if (handle_button(pressed)) {
        reset_measurement();
        return;
    }
    if (window_ms != 0) {
        if (!window_elapsed()) return;
        calculate_frequency(count);
        range_id = select_range(frequency_hz);
    }

    // 首次进入或完成上一个窗口后，才采用新的电位器读数。
    start = count;
    ticks = 0;
    window_ms = select_window(adc);
}

#ifdef STM32F429xx
void meter_init(void)
{
    led_init();
    button_init();
    pot_init();
    counter_init();
    timer_init();  // 确认所有输入输出就绪后再启用 TIM1 中断。
}

// TIM1 负责时间，TIM2 只数外部上升沿。每次中断先取计数快照。
void TIM1_UP_TIM10_IRQHandler(void)
{
    TIM1->SR = 0;
    uint32_t count = read_count();
    int pressed = button_pressed();
    adc_raw = read_pot();
    uint32_t previous_hz = test_hz;
    meter_tick(count, adc_raw, pressed);
    if (previous_hz != test_hz) test_signal_start(test_hz);
    display_range(range_id);
}
#endif
