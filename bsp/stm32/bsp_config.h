/**
 * @file bsp_config.h (STM32F407VGT6)
 * @brief Конфиг стенда: пины LED и параметры кварцев.
 *
 * Стенды с F407VGT6:
 *   - STM32F4-Discovery  — зелёный LED PD12, синий PD15, HSE = 8 МГц (M=8,N=336,P=2 => 168 МГц)
 *   - Nucleo-F4 у F407 нет; кастомные платы с F407VGT6 — HSE зависит от схемы.
 *
 * Выбранный вариант — STM32F4-Discovery (классический стенд для F407VGT6).
 */
#ifndef BSP_CONFIG_H
#define BSP_CONFIG_H

/* STM32F4-Discovery: зелёный LED = PD12. */
#define BSP_LED1_PORT      3u   /* GPIOA=0..GPIOI=8 => D -> 3 */
#define BSP_LED1_PIN       12u

/* HSE_VALUE и таксирование: 8 МГц кварц на Discovery. */
#define BSP_HSE_HZ         8000000ul
#define BSP_CPU_HZ         168000000ul   /* SYSCLK после SystemClock_Config() */

#endif /* BSP_CONFIG_H */
