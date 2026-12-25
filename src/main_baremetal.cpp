/**
 * @file main_baremetal.cpp
 * @brief Blink + RTT-лог БЕЗ RTOS — эталон Этапа 2 (для A/B-сравнения размеров).
 *
 * Собирается вместо src/main.cpp при -DUSE_FREERTOS=OFF:
 *   cmake --preset nrf52840-debug -DUSE_FREERTOS=OFF
 * Разница размеров с/без FreeRTOS — мера «налога RTOS» (см. README, Этап 3).
 *
 * Код идентичен main.cpp Этапа 2 (только перенос файла и @file).
 */
#include "hal_gpio.hpp"
#include "hal_rtt.hpp"
#include "bsp.h"
#include "bsp_led.h"

namespace {

/* Калибровка задержки: nrf52 ~ 5 циклов на итерацию при -O2, M4 ~ 4.
 * Неточность допустима: это blink, не таймер. */
#if defined(__ARM_ARCH_8M_MAIN__) || defined(__ARM_ARCH_7EM__)
constexpr uint32_t kDelayCyclesPerIter = 4;
#else
constexpr uint32_t kDelayCyclesPerIter = 5;
#endif

constexpr uint32_t kBlinkPeriodMs = 500;

void delay_ms(uint32_t ms)
{
    volatile uint32_t iterations =
        (uint32_t)((uint64_t)ms * BSP_CPU_HZ / kDelayCyclesPerIter / 1000u);
    while (iterations--) {
        __asm volatile ("nop");
    }
}

} // namespace

int main()
{
    /* Инициализация BSP (тактирование и пр.) — внутри bsp_init(). */
    bsp_init();

    /* hal::Gpio — тонкая C++17-обёртка над hal_gpio_init/write/toggle.
     * Без исключений/RTTI: любые ошибки порта просто игнорируем (blink). */
    hal::Gpio led(BSP_LED1_PORT, BSP_LED1_PIN);
    led.init(HAL_GPIO_DIR_OUTPUT, HAL_GPIO_PULL_NONE, HAL_GPIO_LEVEL_LOW);

    hal::rtt_printf("[%s] Bare-metal: C++17 blink + RTT (Этап 2, USE_FREERTOS=OFF)\n",
                   TEMPLATE_TARGET_NAME);

    uint32_t n = 0;
    while (true) {
        led.toggle();
        ++n;
        hal::rtt_printf("[%s] LED toggle #%u\n", TEMPLATE_TARGET_NAME, n);
        delay_ms(kBlinkPeriodMs);
    }

    /* Сюда не попадаем. */
}
