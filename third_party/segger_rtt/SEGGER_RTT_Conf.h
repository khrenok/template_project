/**
 * @file SEGGER_RTT_Conf.h
 * @brief Конфигурация SEGGER RTT для универсального шаблона (оба таргета).
 *
 * ЗАМЕНЯЕТ конфиг из nRF5 SDK: оригинальный (sdk/nrf5_sdk/external/segger_rtt/
 * SEGGER_RTT_Conf.h) включает nordic_common.h, app_util_platform.h и
 * sdk_config.h, т.е. собирается только на nRF-таргете. Этот конфиг не тянет
 * зависимостей и работает на любом Cortex-M (nRF52840 и STM32F407 — оба M4).
 *
 * Источник SEGGER_RTT.c/.h/printf.c: nRF5 SDK v17.1.0 (RTT 6.18a, лицензия
 * SEGGER — свободное использование вместе с SEGGER-инструментами).
 */
#ifndef SEGGER_RTT_CONF_H
#define SEGGER_RTT_CONF_H

/*********************************************************************
*
*       Буферы
*
**********************************************************************
*/
/* Буферы: 0-й — «терминал» (printf вниз в hal_rtt.hpp пишет именно в него). */
#define SEGGER_RTT_MAX_NUM_UP_BUFFERS        (2)      // число up-буферов (target -> host)
#define SEGGER_RTT_MAX_NUM_DOWN_BUFFERS      (2)      // число down-буферов (host -> target)

#define BUFFER_SIZE_UP                       (1024)   // up-буфер 0 (Default: 1k)
#define BUFFER_SIZE_DOWN                     (16)     // down-буфер 0 (клавиатура)

#define SEGGER_RTT_PRINTF_BUFFER_SIZE        (64u)    // буфер печати printf

/* При заполнении up-буфера данные теряются (blink не пострадает; для
 * без потерь на дешёвом канале — SEGGER_RTT_MODE_BLOCK_IF_FIFO_FULL). */
#define SEGGER_RTT_MODE_DEFAULT              SEGGER_RTT_MODE_NO_BLOCK_SKIP

#define USE_RTT_ASM                          (0)      // Nordic-рулетка: выключено

/*********************************************************************
*
*       Критические секции (Cortex-M: PRIMASK, inline-asm без CMSIS)
*
**********************************************************************
*/
/* SEGGER_RTT.c вызывает пару LOCK/UNLOCK вокруг атомарных участков:
 * макросы разворачиваются в { сохранение PRIMASK; запрет IRQ; ... ; восстановление; }.
 * Inline-asm вместо CMSIS-инлайн (__disable_irq) — конфиг не должен зависеть
 * от include-путей конкретного SDK (в этом и была проблема оригинала). */
#ifndef SEGGER_RTT_LOCK
  #define SEGGER_RTT_LOCK()   {                                                                   \
      unsigned int _SEGGER_RTT_LockState;                                                         \
      __asm volatile ("mrs %0, primask" : "=r" (_SEGGER_RTT_LockState) : : "memory");             \
      __asm volatile ("cpsid i"   : : : "memory");
  #define SEGGER_RTT_UNLOCK() __asm volatile ("msr primask, %0" : : "r" (_SEGGER_RTT_LockState) : "memory"); \
                            }
#endif

/*********************************************************************
*
*       memcpy-политика
*
**********************************************************************
*/
/* 0 = memcpy (newlib), 1 = побайтовый цикл (мелкие записи без оверхеда). */
#define SEGGER_RTT_MEMCPY_USE_BYTELOOP        (0)

#endif /* SEGGER_RTT_CONF_H */
