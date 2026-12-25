/**
 * @file stm32_hal_conf.h
 * @brief Минимальный конфиг HAL для bare-metal blink (STM32F407VGT6).
 *
 * Только модули, реально линкуемые в Этапе 1: rcc (тактирование), gpio, cortex.
 * Файл наш (bsp/stm32/), не CubeMX-generated — на Этапе 3 CubeMX положит
 * свой hal_conf.h в generated/, но и этот останется для bare-metal-режима.
 *
 * Структура повторяет stm32f4xx_hal_conf_template.h из HAL-драйвера
 * (sdk/stm32_cube_f4/Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_hal_conf_template.h):
 * HAL-заголовки подключаются через #ifdef по этим макросам, поэтому
 * выключенный модуль не тянет за собой ничего лишнего.
 */
#ifndef __STM32F4xx_HAL_CONF_H
#define __STM32F4xx_HAL_CONF_H

/* ########################### Module Selection ############################## */
#define HAL_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED    /* FLASH_LATENCY_x нужны для HAL_RCC_ClockConfig() */
#define HAL_PWR_MODULE_ENABLED     /* __HAL_RCC_PWR_CLK_ENABLE нужен при PLL на 168 МГц */
#define HAL_TIM_MODULE_ENABLED    /* Этап 3: HAL-тик на TIM6 (stm32f4xx_hal_timebase_tim.c из SDK) */
#define HAL_DMA_MODULE_ENABLED   /* Этап 3: ТИПЫ DMA нужны stm32f4xx_hal_tim.h (сам hal_dma.c НЕ линкуется) */
/* Включайте по мере роста проекта, например:
 * #define HAL_UART_MODULE_ENABLED
 */

/* ######################## HSE/HSI Values adaptation ######################## */
#if !defined (HSE_VALUE)
#define HSE_VALUE              8000000U   /*!< кварц STM32F4-Discovery */
#endif
#if !defined (HSE_STARTUP_TIMEOUT)
#define HSE_STARTUP_TIMEOUT    100U
#endif
#if !defined (HSI_VALUE)
#define HSI_VALUE              16000000U
#endif
#if !defined (LSI_VALUE)
#define LSI_VALUE              32000U
#endif
#if !defined (LSE_VALUE)
#define LSE_VALUE              32768U
#endif
#if !defined (LSE_STARTUP_TIMEOUT)
#define LSE_STARTUP_TIMEOUT    5000U
#endif
#if !defined (EXTERNAL_CLOCK_VALUE)
#define EXTERNAL_CLOCK_VALUE   12288000U
#endif

/* ########################### System Configuration ######################### */
/*!< Tick interrupt priority (занят HAL_GetTick) */
#if !defined (TICK_INT_PRIORITY)
#define TICK_INT_PRIORITY      15U
#endif
#if !defined (USE_RTOS)
#define USE_RTOS               0U
#endif
#if !defined (USE_SD_TRANSCIVER)
#define USE_SD_TRANSCIVER      0U
#endif

/*!< PPM: STM32F4 flash 0-wait-state не бывает; реальную latency задаёт код init */
#define VDD_VALUE              3300U

/* ########################### Assert Selection ############################# */
/* #define USE_FULL_ASSERT    1U */   /*!< раскомментируйте для отладочных проверок параметров */

/* Includes ------------------------------------------------------------------*/
#ifdef HAL_RCC_MODULE_ENABLED
 #include "stm32f4xx_hal_rcc.h"
#endif /* HAL_RCC_MODULE_ENABLED */

#ifdef HAL_GPIO_MODULE_ENABLED
 #include "stm32f4xx_hal_gpio.h"
#endif /* HAL_GPIO_MODULE_ENABLED */

#ifdef HAL_CORTEX_MODULE_ENABLED
 #include "stm32f4xx_hal_cortex.h"
#endif /* HAL_CORTEX_MODULE_ENABLED */

#ifdef HAL_FLASH_MODULE_ENABLED
 #include "stm32f4xx_hal_flash.h"
 #include "stm32f4xx_hal_flash_ex.h"
#endif /* HAL_FLASH_MODULE_ENABLED */

#ifdef HAL_PWR_MODULE_ENABLED
 #include "stm32f4xx_hal_pwr.h"
#endif /* HAL_PWR_MODULE_ENABLED */

#ifdef HAL_DMA_MODULE_ENABLED
 #include "stm32f4xx_hal_dma.h"
#endif /* HAL_DMA_MODULE_ENABLED */

#ifdef HAL_TIM_MODULE_ENABLED
 #include "stm32f4xx_hal_tim.h"
#endif /* HAL_TIM_MODULE_ENABLED */

/* Exported macro ------------------------------------------------------------*/
#ifdef  USE_FULL_ASSERT
/**
 * @brief  assert_param — проверка параметров HAL (не для release).
 */
 #define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
/* Prototypes for assert_failed */
 void assert_failed(uint8_t* file, uint32_t line);
#else
 #define assert_param(expr) ((void)0U)
#endif /* USE_FULL_ASSERT */

/* Секция include-совместимости HAL (fp Clang/GCC 64bit) — из шаблона: */
#ifdef __GNUC__
 #ifndef __weak
  #define __weak   __attribute__((weak))
 #endif
 #ifndef __packed
  #define __packed __attribute__((__packed__))
 #endif
#endif /* __GNUC__ */

/* Legacy-макрос из шаблона (не используется, оставлен для полноты): */
#define USE_SPI_CRC                   0U

#endif /* __STM32F4xx_HAL_CONF_H */
