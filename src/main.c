/**
 * @file main.c
 * @brief Blink через платформонезависимый hal_gpio — один и тот же бинарник
 *        по логике для nRF52840 и STM32F407.
 *
 * Задержка — программный цикл, скомпилированный для CPU-frequency цели.
 * На Этапе 3 заменяется на vTaskDelay.
 */
#include "hal_gpio.h"
#include "bsp.h"
#include "bsp_led.h"

/* LED подключён так:
 *   nRF52840 ProMicro-клон: LED1 = P0.15 (конфигурируется в bsp/nrf52840/bsp_config.h)
 *   STM32F407VGT6 Discovery: зелёный LED = PD12 (порт 3, пин 12)
 * src/ оперирует абстрактными port/pin, которые отдаёт BSP.
 */

/* Калибровка задержки: nrf52 ~ 5 циклов на итерацию при -O2, M4 ~ 4.
 * Неточность допустима: это blink, не таймер. */
#if defined(__ARM_ARCH_8M_MAIN__) || defined(__ARM_ARCH_7EM__)
#define DELAY_CYCLES_PER_ITER 4
#else
#define DELAY_CYCLES_PER_ITER 5
#endif

/* Тактовая частота задаёт BSP (константа, не runtime). */
#define CPU_HZ              BSP_CPU_HZ
#define BLINK_PERIOD_MS     500u

static void delay_ms(uint32_t ms)
{
    volatile uint32_t iterations = (uint32_t)((uint64_t)ms * CPU_HZ / DELAY_CYCLES_PER_ITER / 1000u);
    while (iterations--) {
        __asm volatile ("nop");
    }
}

int main(void)
{
    /* Инициализация BSP (тактирование и пр. ) — внутри bsp_init(). */
    bsp_init();

    hal_gpio_init(BSP_LED1_PORT, BSP_LED1_PIN,
                  HAL_GPIO_DIR_OUTPUT, HAL_GPIO_PULL_NONE,
                  HAL_GPIO_LEVEL_LOW);

    while (1) {
        hal_gpio_toggle(BSP_LED1_PORT, BSP_LED1_PIN);
        delay_ms(BLINK_PERIOD_MS);
    }

    /* Сюда не попадаем. */
    return 0;
}
