/**
 * @file hal_gpio.c (nRF52840)
 * @brief Реализация hal_gpio.h через nrfx HAL (registers-level, без драйверов).
 *
 * Слои:  modules/nrfx/hal/nrf_gpio.h  (inline-функции доступа к GPIO).
 * Для blink этого достаточно; GPIOTE (прерывания) появится в Этапе 2.
 *
 * API nrf_gpio (проверено по исходнику):
 *   nrf_gpio_pin_write(pin, value)   value: 0 | !=0
 *   nrf_gpio_pin_read(pin)           возвращает 0 | !=0
 *   nrf_gpio_pin_toggle(pin)
 *   nrf_gpio_cfg(pin, dir, input, pull, drive, sense)
 *   nrf_gpio_pin_pull_set(pin, pull)
 * Абсолютный номер пина: NRF_GPIO_PIN_MAP(port, pin) = (port<<5)|pin.
 */
#include "hal_gpio.h"

#include <nrf.h>          /* modules/nrfx/mdk/nrf52840.h через include-путь     */
#include <nrf_gpio.h>     /* modules/nrfx/hal/nrf_gpio.h                         */

hal_gpio_status_t hal_gpio_init(uint8_t port,
                                uint8_t pin,
                                hal_gpio_dir_t dir,
                                hal_gpio_pull_t pull,
                                hal_gpio_level_t initial_level)
{
    if (port > 1u || pin > 31u) {
        return HAL_GPIO_ERR;
    }

    uint32_t abs_pin = NRF_GPIO_PIN_MAP(port, pin);

    nrf_gpio_pin_pull_t nrf_pull = (pull == HAL_GPIO_PULL_UP)   ? NRF_GPIO_PIN_PULLUP
                                 : (pull == HAL_GPIO_PULL_DOWN) ? NRF_GPIO_PIN_PULLDOWN
                                                                : NRF_GPIO_PIN_NOPULL;

    if (dir == HAL_GPIO_DIR_OUTPUT) {
        /* Сначала уровень, потом направление — чтобы не мигнуть при init. */
        nrf_gpio_pin_write(abs_pin, (initial_level == HAL_GPIO_LEVEL_HIGH) ? 1u : 0u);
        nrf_gpio_cfg(abs_pin,
                     NRF_GPIO_PIN_DIR_OUTPUT,
                     NRF_GPIO_PIN_INPUT_DISCONNECT,
                     nrf_pull,
                     NRF_GPIO_PIN_S0S1,
                     NRF_GPIO_PIN_NOSENSE);
    } else {
        nrf_gpio_cfg(abs_pin,
                     NRF_GPIO_PIN_DIR_INPUT,
                     NRF_GPIO_PIN_INPUT_CONNECT,
                     nrf_pull,
                     NRF_GPIO_PIN_S0S1,
                     NRF_GPIO_PIN_NOSENSE);
    }

    return HAL_GPIO_OK;
}

hal_gpio_status_t hal_gpio_write(uint8_t port, uint8_t pin, hal_gpio_level_t level)
{
    if (port > 1u || pin > 31u) {
        return HAL_GPIO_ERR;
    }
    nrf_gpio_pin_write(NRF_GPIO_PIN_MAP(port, pin),
                       (level == HAL_GPIO_LEVEL_HIGH) ? 1u : 0u);
    return HAL_GPIO_OK;
}

hal_gpio_level_t hal_gpio_read(uint8_t port, uint8_t pin)
{
    if (port > 1u || pin > 31u) {
        return HAL_GPIO_LEVEL_LOW;
    }
    return (nrf_gpio_pin_read(NRF_GPIO_PIN_MAP(port, pin)) != 0u)
               ? HAL_GPIO_LEVEL_HIGH
               : HAL_GPIO_LEVEL_LOW;
}

hal_gpio_status_t hal_gpio_toggle(uint8_t port, uint8_t pin)
{
    if (port > 1u || pin > 31u) {
        return HAL_GPIO_ERR;
    }
    nrf_gpio_pin_toggle(NRF_GPIO_PIN_MAP(port, pin));
    return HAL_GPIO_OK;
}
