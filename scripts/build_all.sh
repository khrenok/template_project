#!/usr/bin/env bash
# ==============================================================================
# Проверочная сборка всех пресетов (Этап 3: FreeRTOS + C++17 + SEGGER RTT).
# Использование: ./scripts/build_all.sh [--clean]
# Требует: cmake>=3.20, ninja, arm-none-eabi-gcc И arm-none-eabi-g++ в PATH.
# ==============================================================================
set -euo pipefail
cd "$(dirname "$0")/.."

PRESETS=(nrf52840-debug nrf52840-release stm32-debug stm32-release nrf52840-s140)

if [[ "${1:-}" == "--clean" ]]; then
    echo ">>> Очистка build/ ..."
    rm -rf build
fi

echo ">>> Проверка инструментов ..."
command -v cmake            >/dev/null || { echo "cmake не найден";            exit 1; }
command -v ninja            >/dev/null || { echo "ninja не найден";            exit 1; }
command -v arm-none-eabi-gcc >/dev/null || { echo "arm-none-eabi-gcc не найден"; exit 1; }
command -v arm-none-eabi-g++ >/dev/null || { echo "arm-none-eabi-g++ не найден (Этап 2: нужен C++)"; exit 1; }

echo ">>> Проверка SDK-сабмодулей ..."
[[ -f sdk/nrf5_sdk/modules/nrfx/mdk/gcc_startup_nrf52840.S ]] \
    || { echo "ОШИБКА: sdk/nrf5_sdk пуст. Выполните: git submodule update --init sdk/nrf5_sdk"; exit 1; }
[[ -f sdk/stm32_cube_f4/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c ]] \
    || { echo "ОШИБКА: HAL CubeF4 пуст. Выполните: git submodule update --init --recursive sdk/stm32_cube_f4"; exit 1; }
[[ -f sdk/freertos_kernel/tasks.c ]] \
    || { echo "ОШИБКА: sdk/freertos_kernel пуст. Выполните: git submodule update --init sdk/freertos_kernel"; exit 1; }

FAIL=0
for p in "${PRESETS[@]}"; do
    echo
    echo "==================================================================="
    echo ">>> Пресет: $p"
    echo "==================================================================="
    if cmake --preset "$p" && cmake --build "build/$p"; then
        echo ">>> $p: OK"
    else
        echo ">>> $p: FAIL"
        FAIL=1
    fi
done

echo
echo ">>> Итоговые размеры (критерий Этапа 3: flash < 32 КБ — FreeRTOS + heap_4 16К + TIM6-таймбейс):"
for p in "${PRESETS[@]}"; do
    # glob в [[ -f ]] не раскрывается — ищем файл через ls
    elf="$(ls build/$p/*_blink.elf 2>/dev/null | head -1 || true)"
    if [[ -n "$elf" ]]; then
        arm-none-eabi-size "$elf" | tail -1 \
          | awk -v p="$p" '{flash=$1+$2; printf "  %-18s text=%-6s data=%-6s bss=%-6s flash=%d б %s\n",
              p, $1, $2, $3, flash, (flash<32768 ? "OK" : "ПРЕВЫШЕНИЕ")}'
    else
        echo "  $p: ELF не найден"
    fi
done

exit $FAIL
