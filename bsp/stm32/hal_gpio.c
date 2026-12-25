/**
 * @file hal_gpio.c (STM32F407VGT6)
 * @brief Реализация hal_gpio.h через STM32 HAL (из submodule stm32_cube_f4).
 *
 * Слои: stm32f4xx_hal_gpio/rcc (sdk/stm32_cube_f4/Drivers/STM32F4xx_HAL_Driver).
 * В Этапе 1 HAL инициализируется вручную (bsp_init), на Этапе 3 — CubeMX.
 */
#include "hal_gpio.h"

#include "stm32f4xx_hal.h"
#include "bsp_config.h"

/* Таблица портов GPIOA..GPIOI — базовые адреса определены в stm32f407xx.h. */
static GPIO_TypeDef *const gpio_ports[] = {
    GPIOA, GPIOB, GPIOC, GPIOD, GPIOE, GPIOF, GPIOG, GPIOH, GPIOI
};

static uint32_t hal_to_hal_pull(hal_gpio_pull_t pull)
{
    switch (pull) {
    case HAL_GPIO_PULL_UP:   return GPIO_PULLUP;
    case HAL_GPIO_PULL_DOWN: return GPIO_PULLDOWN;
    default:                 return GPIO_NOPULL;
    }
}

hal_gpio_status_t hal_gpio_init(uint8_t port,
                                uint8_t pin,
                                hal_gpio_dir_t dir,
                                hal_gpio_pull_t pull,
                                hal_gpio_level_t initial_level)
{
    if (port >= sizeof(gpio_ports) / sizeof(gpio_ports[0]) || pin > 15u) {
        return HAL_GPIO_ERR;
    }

    GPIO_InitTypeDef gpio = { 0 };

    /* Номер пина в STM32 HAL задаётся битовой маской. */
    gpio.Pin = (uint16_t)(1u << pin);
    gpio.Mode = (dir == HAL_GPIO_DIR_OUTPUT) ? GPIO_MODE_OUTPUT_PP
                                             : GPIO_MODE_INPUT;
    gpio.Pull = hal_to_hal_pull(pull);
    gpio.Speed = GPIO_SPEED_FREQ_LOW;

    /* Тактирование порта GPIOx (RCC AHB1ENR) — без макроса-развилки по портам,
     * т.к. __HAL_RCC_GPIOx_CLK_ENABLE возвращает 32-битную маску. */
    switch (port) {
    case 0: __HAL_RCC_GPIOA_CLK_ENABLE(); break;
    case 1: __HAL_RCC_GPIOB_CLK_ENABLE(); break;
    case 2: __HAL_RCC_GPIOC_CLK_ENABLE(); break;
    case 3: __HAL_RCC_GPIOD_CLK_ENABLE(); break;
    case 4: __HAL_RCC_GPIOE_CLK_ENABLE(); break;
    case 5: __HAL_RCC_GPIOF_CLK_ENABLE(); break;
    case 6: __HAL_RCC_GPIOG_CLK_ENABLE(); break;
    case 7: __HAL_RCC_GPIOH_CLK_ENABLE(); break;
    case 8: __HAL_RCC_GPIOI_CLK_ENABLE(); break;
    default: return HAL_GPIO_ERR;
    }

    HAL_GPIO_Init(gpio_ports[port], &gpio);

    if (dir == HAL_GPIO_DIR_OUTPUT) {
        HAL_GPIO_WritePin(gpio_ports[port], gpio.Pin,
                          (initial_level == HAL_GPIO_LEVEL_HIGH) ? GPIO_PIN_SET
                                                                 : GPIO_PIN_RESET);
    }

    return HAL_GPIO_OK;
}

hal_gpio_status_t hal_gpio_write(uint8_t port, uint8_t pin, hal_gpio_level_t level)
{
    if (port >= sizeof(gpio_ports) / sizeof(gpio_ports[0]) || pin > 15u) {
        return HAL_GPIO_ERR;
    }
    HAL_GPIO_WritePin(gpio_ports[port], (uint16_t)(1u << pin),
                      (level == HAL_GPIO_LEVEL_HIGH) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return HAL_GPIO_OK;
}

hal_gpio_level_t hal_gpio_read(uint8_t port, uint8_t pin)
{
    if (port >= sizeof(gpio_ports) / sizeof(gpio_ports[0]) || pin > 15u) {
        return HAL_GPIO_LEVEL_LOW;
    }
    return (HAL_GPIO_ReadPin(gpio_ports[port], (uint16_t)(1u << pin)) == GPIO_PIN_SET)
               ? HAL_GPIO_LEVEL_HIGH
               : HAL_GPIO_LEVEL_LOW;
}

hal_gpio_status_t hal_gpio_toggle(uint8_t port, uint8_t pin)
{
    if (port >= sizeof(gpio_ports) / sizeof(gpio_ports[0]) || pin > 15u) {
        return HAL_GPIO_ERR;
    }
    HAL_GPIO_TogglePin(gpio_ports[port], (uint16_t)(1u << pin));
    return HAL_GPIO_OK;
}
