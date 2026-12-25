/**
 * @file hal_gpio.hpp
 * @brief C++17-обёртка hal::Gpio поверх C-API hal_gpio.h (Этап 2).
 *
 * Тонкая value-обёртка: никаких виртуальных функций, исключений и RTTI
 * (проект собирается с -fno-exceptions -fno-rtti). Объект хранит только
 * port/pin, все методы инлайнятся в вызовы C-API, поэтому образ не толстеет.
 * C-API (hal_gpio.h) остаётся полноценным: C-код BSP пользуется им напрямую.
 */
#ifndef HAL_GPIO_HPP
#define HAL_GPIO_HPP

#include "hal_gpio.h"

namespace hal {

class Gpio {
public:
    /// Пин идентифицируется так же, как в C-API: целые port/pin.
    constexpr Gpio(uint8_t port, uint8_t pin) noexcept
        : port_(port), pin_(pin) {}

    constexpr uint8_t port() const noexcept { return port_; }
    constexpr uint8_t pin()  const noexcept { return pin_; }

    /// Настроить направление/подтяжку/стартовый уровень (повторный вызов безопасен).
    hal_gpio_status_t init(hal_gpio_dir_t dir,
                           hal_gpio_pull_t pull,
                           hal_gpio_level_t initial_level) noexcept
    {
        return hal_gpio_init(port_, pin_, dir, pull, initial_level);
    }

    void write(hal_gpio_level_t level) noexcept
    {
        (void)hal_gpio_write(port_, pin_, level);
    }

    void set()    noexcept { write(HAL_GPIO_LEVEL_HIGH); }
    void clear()  noexcept { write(HAL_GPIO_LEVEL_LOW);  }
    void toggle() noexcept { (void)hal_gpio_toggle(port_, pin_); }

    hal_gpio_level_t read() const noexcept
    {
        return hal_gpio_read(port_, pin_);
    }

private:
    uint8_t port_;
    uint8_t pin_;
};

} // namespace hal

#endif /* HAL_GPIO_HPP */
