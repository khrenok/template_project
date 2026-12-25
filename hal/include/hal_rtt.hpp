/**
 * @file hal_rtt.hpp
 * @brief Платформонезависимое RTT-логирование (Этап 2): hal::rtt_printf().
 *
 * RTT — ЕДИНСТВЕННЫЙ канал логов шаблона (политика: без UART-логов и
 * semihosting'а). Источник — SEGGER RTT 6.18a из сабмодуля nRF5 SDK
 * (sdk/nrf5_sdk/external/segger_rtt); наш конфиг — third_party/segger_rtt
 * (форс-инклюд перекрывает nordic-зависимый оригинал). Код RTT — общий
 * для обоих таргетов: это чистый Cortex-M-код, никакой nRF-специфики.
 *
 * «extern "C"-обёртка» из плана Этапа 2: ревизии SEGGER_RTT.h имеют
 * собственные extern "C"-скобки лишь частично, а прототипа vprintf в
 * заголовке нет вовсе (живёт только в .c) — поэтому включение и недостающий
 * прототип оформлены здесь вручную. Без этого C++-линковка падает на
 * mangling-именах.
 */
#ifndef HAL_RTT_HPP
#define HAL_RTT_HPP

#include <cstdarg>
#include <cstdint>

extern "C" {
/* Наш конфиг — ДО SEGGER_RTT.h: он ставит guard SEGGER_RTT_CONF_H, и
 * nordic-версия (лежит рядом с SEGGER_RTT.h внутри SDK) пропускается.
 * В CMake то же сделано для SEGGER_RTT.c через -include. */
#include "SEGGER_RTT_Conf.h"
#include "SEGGER_RTT.h"
/* Прототипа vprintf нет в SEGGER_RTT.h — объявляем сами.
 * Совпадает с определением в SEGGER_RTT_printf.c (RTT 6.18a). */
int SEGGER_RTT_vprintf(unsigned BufferIndex, const char* sFormat, va_list* pParamList);
}

namespace hal {

/// printf в RTT up-буфер 0 (терминал). RTT лениво инициализируется при
/// первой записи (поведение SEGGER_RTT.c 6.18a), SEGGER_RTT_Init() не нужен.
inline int rtt_printf(const char* fmt, ...) noexcept
{
    va_list args;
    va_start(args, fmt);
    int r = SEGGER_RTT_vprintf(0, fmt, &args);
    va_end(args);
    return r;
}

/// Строка без форматирования (быстрее printf).
inline void rtt_write(const char* s) noexcept
{
    (void)SEGGER_RTT_WriteString(0, s);
}

} // namespace hal

#endif /* HAL_RTT_HPP */
