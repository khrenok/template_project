/**
 * @file bsp_nrf52840.c
 * @brief Стартовая инициализация nRF52840: системный тайминг, LFCLK-заглушка.
 *
 * nRF5 SDK стартует сам через gcc_startup_nrf52840.S -> SystemInit
 * (system_nrf52840.c, включён в SDK). Здесь только конфигурация, зависящая
 * от приложения.
 */
#include "nrf.h"
#include "bsp_config.h"
#include "bsp_led.h"
#include "hal_gpio.h"

void bsp_init(void)
{
    /* Bare-metal blink: SystemInit (из SDK, modules/nrfx/mdk/system_nrf52840.c)
     * уже настроил HFCLK = 64 МГц (внутренний RC-осциллятор не используется,
     * CHIP отброшен — nRF52840 стартует на 64 МГц без внешных кварцев). */
}
