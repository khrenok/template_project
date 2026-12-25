/**
 * @file bsp_led.h
 * @brief Пины LED и частота CPU конкретного стенда.
 *
 * Это общий интерфейс (hal/include/): src/ включает его, а значения
 * поставляет BSP выбранного TARGET через свой bsp_config.h (см. include-пути).
 */
#ifndef BSP_LED_H
#define BSP_LED_H

#include "bsp_config.h"   /* BSP_CPU_HZ, BSP_LED1_PORT, BSP_LED1_PIN — из bsp/<target>/ */

#ifndef BSP_CPU_HZ
#error "BSP_CPU_HZ не определён: проверьте bsp/<target>/bsp_config.h"
#endif
#ifndef BSP_LED1_PORT
#error "BSP_LED1_PORT не определён: проверьте bsp/<target>/bsp_config.h"
#endif
#ifndef BSP_LED1_PIN
#error "BSP_LED1_PIN не определён: проверьте bsp/<target>/bsp_config.h"
#endif

#endif /* BSP_LED_H */
