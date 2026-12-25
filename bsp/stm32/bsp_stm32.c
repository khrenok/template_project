/**
 * @file bsp_stm32.c
 * @brief Инициализация STM32F407VGT6 (стенд STM32F4-Discovery):
 *        тактирование 168 МГц (HSE 8 МГц, PLL M=8 N=336 P=2).
 *
 * Этап 3 (USE_FREERTOS=ON): HAL_Init() вызывает наш сильный HAL_InitTick() из
 * stm32f4xx_hal_timebase_tim.c (сабмодуль CubeF4) — HAL-тик живёт на TIM6,
 * а SysTick со старта планировщика принадлежит FreeRTOS.
 * USE_FREERTOS=OFF: HAL-тик остаётся на SysTick (эталон Этапа 2).
 */
#include "stm32f4xx_hal.h"
#include "bsp_config.h"

void bsp_init(void)
{
    /* Сброс периферии и тактирование — стандартный CubeMX-паттерн,
     * скопированный из HAL_Init/SystemClock_Config (main.c шаблона CubeMX).
     * На Этапе 3 этот код заменит CubeMX-generated main.c. */
    HAL_Init();

    /* ---------------- SystemClock_Config: HSE 8 МГц -> PLL -> 168 МГц ------- */
    RCC_OscInitTypeDef osc = { 0 };
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState       = RCC_HSE_ON;
    osc.PLL.PLLState   = RCC_PLL_ON;
    osc.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM       = 8;    /* VCO input = 8/8 = 1 МГц  */
    osc.PLL.PLLN       = 336;  /* VCO out  = 336 МГц        */
    osc.PLL.PLLP       = RCC_PLLP_DIV2;  /* SYSCLK = 168 МГц */
    osc.PLL.PLLQ       = 7;    /* USB OTG FS = 48 МГц (не используется) */
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        while (1) { /* тактирование не завелось — зависаем (blink не критичен) */ }
    }

    RCC_ClkInitTypeDef clk = { 0 };
    clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;    /* HCLK  = 168 МГц */
    clk.APB1CLKDivider = RCC_HCLK_DIV4;      /* APB1  = 42 МГц */
    clk.APB2CLKDivider = RCC_HCLK_DIV2;      /* APB2  = 84 МГц */
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK) {
        while (1) { }
    }
}
