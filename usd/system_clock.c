#include "system_clock.h"
#include "stm32f4xx.h"

#define PLL_M 8U
#define PLL_N 336U
#define PLL_P 2U
#define PLL_Q 7U

static bool clock_ready = false;

system_clock_result_t system_clock_init(void)
{
    uint32_t timeout;

    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    (void)RCC->APB1ENR;

#ifdef PWR_CR_VOS
    PWR->CR |= PWR_CR_VOS;
#endif

    RCC->CR |= RCC_CR_HSEON;

    timeout = 1000000U;
    while ((RCC->CR & RCC_CR_HSERDY) == 0U) {
        if (--timeout == 0U) {
            return SYSTEM_CLOCK_ERROR_HSE_FAILED;
        }
    }

    RCC->CR &= ~RCC_CR_PLLON;

    timeout = 1000000U;
    while ((RCC->CR & RCC_CR_PLLRDY) != 0U) {
        if (--timeout == 0U) {
            return SYSTEM_CLOCK_ERROR_PLL_FAILED;
        }
    }

    RCC->PLLCFGR =
        (PLL_M & RCC_PLLCFGR_PLLM) |
        ((PLL_N << RCC_PLLCFGR_PLLN_Pos) & RCC_PLLCFGR_PLLN) |
        (((PLL_P / 2U - 1U) << RCC_PLLCFGR_PLLP_Pos) &
         RCC_PLLCFGR_PLLP) |
        ((PLL_Q << RCC_PLLCFGR_PLLQ_Pos) & RCC_PLLCFGR_PLLQ) |
        RCC_PLLCFGR_PLLSRC_HSE;

    RCC->CFGR &= ~(RCC_CFGR_HPRE |
                   RCC_CFGR_PPRE1 |
                   RCC_CFGR_PPRE2);

    RCC->CFGR |= RCC_CFGR_PPRE1_2 |
                 RCC_CFGR_PPRE1_0;

    RCC->CFGR |= RCC_CFGR_PPRE2_2;

    FLASH->ACR =
        FLASH_ACR_PRFTEN |
        FLASH_ACR_ICEN |
        FLASH_ACR_DCEN |
        FLASH_ACR_LATENCY_5WS;

    RCC->CR |= RCC_CR_PLLON;

    timeout = 1000000U;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U) {
        if (--timeout == 0U) {
            return SYSTEM_CLOCK_ERROR_PLL_FAILED;
        }
    }

    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;

    timeout = 1000000U;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
        if (--timeout == 0U) {
            return SYSTEM_CLOCK_ERROR_TIMEOUT;
        }
    }

    SystemCoreClockUpdate();

    if (SystemCoreClock != SYSTEM_CLOCK_FREQ) {
        clock_ready = false;
        return SYSTEM_CLOCK_ERROR_INVALID_CONFIG;
    }

    clock_ready = true;
    return SYSTEM_CLOCK_OK;
}

uint32_t system_clock_get_frequency(void)
{
    return SystemCoreClock;
}

bool system_clock_is_ready(void)
{
    return clock_ready &&
           ((RCC->CR & RCC_CR_PLLRDY) != 0U) &&
           (SystemCoreClock == SYSTEM_CLOCK_FREQ);
}

system_clock_result_t system_clock_wait_ready(uint32_t timeout_ms)
{
    if (timeout_ms == 0U) {
        while (!system_clock_is_ready()) {
        }
        return SYSTEM_CLOCK_OK;
    }

    volatile uint32_t count = timeout_ms * 1000U;

    while (count-- != 0U) {
        if (system_clock_is_ready()) {
            return SYSTEM_CLOCK_OK;
        }
    }

    return SYSTEM_CLOCK_ERROR_TIMEOUT;
}
