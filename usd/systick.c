#include "systick.h"
#include "stm32f4xx.h"

#define TIMx TIM2
#define TIMx_IRQn TIM2_IRQn

#define TIM2_CLK_ENABLE() do { \
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; \
    (void)RCC->APB1ENR; \
} while (0)

#define TIM_BASE_CLK 84000000UL
#define TIM_PRESCALER ((TIM_BASE_CLK / 1000000UL) - 1)
#define MS_UPDATE_RATE 1000UL

static volatile uint32_t ms_ticks = 0;

static void tim2_config(void)
{
    TIM2_CLK_ENABLE();

    TIMx->CR1 = 0;
    TIMx->SR = 0;

    TIMx->PSC = (uint32_t)TIM_PRESCALER;
    TIMx->ARR = MS_UPDATE_RATE - 1;

    TIMx->EGR |= TIM_EGR_UG;
    TIMx->DIER |= TIM_DIER_UIE;
    TIMx->CR1 |= TIM_CR1_CEN;
}

void TIM2_IRQHandler(void)
{
    if (TIMx->SR & TIM_SR_UIF) {
        TIMx->SR = ~TIM_SR_UIF;
        ms_ticks++;
    }
}

systick_result_t systick_init(bool enable_interrupt)
{
    tim2_config();

    if (enable_interrupt) {
        NVIC_SetPriority(TIMx_IRQn, 5);
        NVIC_EnableIRQ(TIMx_IRQn);
    } else {
        NVIC_DisableIRQ(TIMx_IRQn);
    }

    return SYSTICK_OK;
}

uint32_t systick_get_ms(void)
{
    while (TIMx->SR & TIM_SR_UIF) {
        TIMx->SR = ~TIM_SR_UIF;
        ms_ticks++;
    }

    return ms_ticks;
}

uint32_t systick_get_us(void)
{
    uint32_t timer_count = TIMx->CNT;
    return (ms_ticks * 1000) + timer_count;
}

void systick_delay_ms(uint32_t ms)
{
    uint32_t start = systick_get_ms();

    while (!systick_is_timeout(start, ms)) {
        __NOP();
    }
}

void systick_delay_us(uint32_t us)
{
    uint32_t start_count = TIMx->CNT;
    uint32_t elapsed = 0;

    while (elapsed < us) {
        uint32_t current_count = TIMx->CNT;

        if (current_count >= start_count) {
            elapsed = current_count - start_count;
        } else {
            elapsed = (MS_UPDATE_RATE - start_count) + current_count;
        }
    }
}

bool systick_is_timeout(uint32_t start_time, uint32_t timeout_ms)
{
    uint32_t current_time = systick_get_ms();
    uint32_t elapsed = current_time - start_time;

    return (elapsed >= timeout_ms);
}
