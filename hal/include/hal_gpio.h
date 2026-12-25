/**
 * @file hal_gpio.h
 * @brief Платформонезависимый интерфейс GPIO.
 *
 * src/ включает ТОЛЬКО этот заголовок и никогда не знает,
 * какой MCU под ним. Реализация — в bsp/<target>/.
 *
 * Этап 1 — чистый C (флаги GPIO). На Этапе 2 поверх этого
 * появится C++-обёртка hal::Gpio с RAII, не ломающая C-API.
 */
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Логические уровни. */
typedef enum {
    HAL_GPIO_LEVEL_LOW  = 0,
    HAL_GPIO_LEVEL_HIGH = 1
} hal_gpio_level_t;

/* Направление. */
typedef enum {
    HAL_GPIO_DIR_INPUT  = 0,
    HAL_GPIO_DIR_OUTPUT = 1
} hal_gpio_dir_t;

/* Начальное состояние выхода (используется при dir == OUTPUT). */
typedef enum {
    HAL_GPIO_PULL_NONE = 0,
    HAL_GPIO_PULL_UP   = 1,
    HAL_GPIO_PULL_DOWN = 2
} hal_gpio_pull_t;

/* Результат операции. */
typedef enum {
    HAL_GPIO_OK = 0,
    HAL_GPIO_ERR = 1
} hal_gpio_status_t;

/**
 * @brief Инициализация вывода (безопасна при повторном вызове).
 *
 * @param port  индекс порта: nRF52840 — 0..1 (P0/P1), STM32 — 0..8 (GPIOA..GPIOI)
 * @param pin   номер пина внутри порта: nRF — 0..31, STM32 — 0..15
 * @param dir   направление
 * @param pull  подтяжка
 * @param initial_level стартовый уровень, если dir == HAL_GPIO_DIR_OUTPUT
 *
 * @return HAL_GPIO_OK / HAL_GPIO_ERR
 */
hal_gpio_status_t hal_gpio_init(uint8_t port,
                                uint8_t pin,
                                hal_gpio_dir_t dir,
                                hal_gpio_pull_t pull,
                                hal_gpio_level_t initial_level);

/** @brief Записать уровень в выход. */
hal_gpio_status_t hal_gpio_write(uint8_t port,
                                 uint8_t pin,
                                 hal_gpio_level_t level);

/** @brief Прочитать уровень (работает и для входа, и для выхода). */
hal_gpio_level_t hal_gpio_read(uint8_t port, uint8_t pin);

/** @brief Переключить выход в противоположный уровень. */
hal_gpio_status_t hal_gpio_toggle(uint8_t port, uint8_t pin);

#ifdef __cplusplus
}
#endif

#endif /* HAL_GPIO_H */
