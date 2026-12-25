# Универсальный embedded-шаблон: nRF52840 + STM32F407

Бизнес-логика в `src/` не знает, на каком MCU она запущена. Смена целевого
контроллера — переключение пресета CMake в VSCode. SDK подключены как
git-submodule, startup/линкеры используются напрямую из SDK без копирования.

## Конфигурация Этапа 1

| Параметр | Значение |
|---|---|
| nRF52840 | плата ProMicro-формата (Nice Nano: LED P0.15), без SoftDevice, GPIO через nrfx HAL |
| STM32 | STM32F407VGT6, стенд STM32F4-Discovery (зелёный LED PD12), HAL из CubeF4 |
| Режим | bare-metal, язык C (C++17 появятся в Этапе 2) |

## Структура

```
template_project/
├── CMakeLists.txt               # корень: TARGET -> выбор BSP, пост-билд
├── CMakePresets.json            # 4 пресета: {nrf52840, stm32} x {debug, release}
├── cmake/
│   └── arm-none-eabi-gcc.cmake  # тулчейн
├── hal/include/                 # ПЛАТФОРМОНЕЗАВИСИМЫЕ интерфейсы
│   ├── hal_gpio.h               #   GPIO API (port, pin, dir, pull, level)
│   ├── bsp.h                    #   bsp_init()
│   └── bsp_led.h                 #   BSP_LED1_PORT/PIN, BSP_CPU_HZ из bsp_config.h
├── bsp/
│   ├── nrf52840/                # реализация для nRF52840
│   │   ├── CMakeLists.txt       #   подключает SDK-файлы напрямую (пути ниже)
│   │   ├── bsp_config.h          #   LED-пин платы, CPU_HZ
│   │   ├── sdk_config.h          #   минимальный конфиг nrfx
│   │   ├── hal_gpio.c            #   через modules/nrfx/hal/nrf_gpio.h
│   │   └── bsp_nrf52840.c        #   bsp_init()
│   └── stm32/                   # реализация для STM32F407
│       ├── CMakeLists.txt       #   HAL/CMSIS из submodule, линкер из CubeF4 Projects
│       ├── bsp_config.h          #   LED-пин PD12, HSE 8МГц, 168 МГц
│       ├── stm32f4xx_hal_conf.h #   минимальный конфиг HAL (rcc/gpio/cortex/flash/pwr)
│       ├── hal_gpio.c            #   через HAL (HAL_GPIO_*)
│       └── bsp_stm32.c           #   тактирование 168 МГц (HSE→PLL M8 N336 P2)
├── src/
│   └── main.c                   # blink — одинаковый для обоих MCU
├── sdk/                         # git submodules (см. .gitmodules)
│   ├── nrf5_sdk/                #   nRF5 SDK v17.1.0 (зеркало greenlsi)
│   └── stm32_cube_f4/           #   STM32CubeF4 v1.28.0 (+2 вложенных сабмодуля)
└── scripts/
    └── build_all.sh             # проверочная сборка всех пресетов
```

## Быстрый старт

```bash
# 1) Клонировать с сабмодулями (5–10 минут, ~1.7 ГБ)
git clone --recursive <url> template_project
cd template_project

# Если клонировали без --recursive:
git submodule update --init --recursive

# ВАЖНО: у CubeF4 есть вложенные сабмодули (HAL, cmsis_device_f4) —
# --recursive обязателен, иначе не будет startup_stm32f407xx.s и HAL.

# 2) Сборка (нужны: cmake>=3.20, ninja, arm-none-eabi-gcc)
cmake --preset nrf52840-debug && cmake --build build/nrf52840-debug
cmake --preset stm32-debug    && cmake --build build/stm32-debug

# 3) Результат в build/<preset>/
#    nrf52840_blink.elf/.bin/.hex/.map/.lst
```

## Точные пути к файлам в SDK (проверены в этой сборке)

### nRF5 SDK v17.1.0 (sdk/nrf5_sdk/)

| Файл | Путь в SDK |
|---|---|
| startup (GCC) | `modules/nrfx/mdk/gcc_startup_nrf52840.S` |
| system | `modules/nrfx/mdk/system_nrf52840.c` |
| линкер | `modules/nrfx/mdk/nrf52840_xxaa.ld` (+ `INCLUDE "nrf_common.ld"` → нужен `-L modules/nrfx/mdk`) |
| заголовки чипа | `modules/nrfx/mdk/` (nrf52840.h, nrf52840_peripherals.h, compiler_abstraction.h) |
| GPIO HAL | `modules/nrfx/hal/nrf_gpio.h` (API: nrf_gpio_pin_write/read/toggle, nrf_gpio_cfg, NRF_GPIO_PIN_MAP) |
| CMSIS core | `components/toolchain/cmsis/include/` (core_cm4.h) |
| nrfx config | `integration/nrfx/` (nrfx_config.h → включает ваш sdk_config.h; nrfx_glue.h) |
| nrf_assert.h | `components/libraries/util/` (тянется из nrfx_glue.h) |
| nrf_error.h (без SoftDevice) | `components/drivers_nrf/nrf_soc_nosd/` |
| SVD для отладки | `modules/nrfx/mdk/nrf52840.svd` (Этап 2) |

**Почему не `components/toolchain/gcc/gcc_nrf52.ld`** — он для nRF52-общий,
для 52840 нужен именно `nrf52840_xxaa.ld` из MDK (учитывает 256КБ RAM / 1МБ Flash).

### STM32CubeF4 v1.28.0 (sdk/stm32_cube_f4/)

| Файл | Путь в SDK |
|---|---|
| startup (GCC) | `Drivers/CMSIS/Device/ST/STM32F4xx/Source/Templates/gcc/startup_stm32f407xx.s` |
| system | `Drivers/CMSIS/Device/ST/STM32F4xx/Source/Templates/system_stm32f4xx.c` |
| заголовок чипа | `Drivers/CMSIS/Device/ST/STM32F4xx/Include/stm32f407xx.h` |
| CMSIS core | `Drivers/CMSIS/Include/core_cm4.h` |
| HAL-драйверы | `Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal*.c` (submodule!) |
| HAL заголовки | `Drivers/STM32F4xx_HAL_Driver/Inc/` |
| линкер (GCC) | `Projects/STM32F4-Discovery/Examples/GPIO/GPIO_EXTI/STM32CubeIDE/STM32F407VGTX_FLASH.ld` |

**Подводный камень линкера:** CubeF4 НЕ содержит GCC-линкер в CMSIS-пакете
(только startup). Рабочий линкер-скрипт для F407VG берём из примера Projects
(STM32CubeIDE-скрипты совместимы с arm-none-eabi-gcc). Он рассчитан на
1024КБ Flash / 128КБ RAM / 64КБ CCM — соответствует F407VGT6.

**Подводный камень сабмодулей:** `Drivers/STM32F4xx_HAL_Driver` и
`Drivers/CMSIS/Device/ST/STM32F4xx` — сами сабмодули CubeF4. Без
`--recursive` клон будет «пустым» и сборка упадёт на первом #include.

## Сборка (проверено в песочнице)

```
nrf52840-debug   : text=3724  data=12  bss=32    → flash 3736 б
nrf52840-release : text=1680  data=12  bss=32    → flash 1692 б
stm32-debug      : text=4700  data=20  bss=1572  → flash 4720 б
stm32-release    : text=4088  data=20  bss=1572  → flash 4108 б
```

BSS у STM32 = стек+куча из линкер-скрипта (`_Min_Heap_Size=0x200 + _Min_Stack_Size=0x400`
— выделены в `_user_heap_stack`), у nRF линкер задаёт стек отдельно.

## Прошивка

```bash
# nRF52840 (J-Link, ProMicro-плата имеет onboard J-Link? — обычно нет,
# нужен внешний J-Link/BMP; bootloader-вариант: double-tap reset → UF2)
# J-Link:
JLinkExe -device nRF52840_xxAA -if SWD -speed 4000 -autoconnect 1
JLink> loadfile build/nrf52840-debug/nrf52840_blink.hex
JLink> r
JLink> g

# STM32F4-Discovery (ST-Link V2, onboard):
openocd -f board/st_nucleo_f4.cfg 2>/dev/null || \
st-flash write build/stm32-debug/stm32_blink.bin 0x08000000
# или через J-Link так же, как nRF (device STM32F407VG)
```

## Архитектурные решения Этапа 1

1. **Целочисленный `port/pin` вместо указателей** — hal_gpio.h не тащит
   типы SDK, реализация маппит их в свои таблицы (NRF_GPIO_PIN_MAP / GPIOA..I).

2. **`bsp_config.h` в каждом BSP** — все параметры стенда (LED-пин, кварц,
   CPU_HZ) в одном месте. `hal/include/bsp_led.h` только проверяет их
   наличие через #error.

3. **ABI-флаги экспортируются в корень** (`BSP_CPU_FLAGS` через PARENT_SCOPE):
   -mcpu/-mfloat-abi обязательны ВСЕМ таргетам, иначе линкер падает с
   "uses VFP register arguments, ... does not".

4. **Каждая SDK — отдельная статическая библиотека** (`bsp_*_sdk_extra`):
   их PUBLIC-include-пути видны через транзитивность, но НЕ смешиваются
   между nRF и STM32 пресетами (в каждой сборке активен только один BSP).

5. **Линкер-скрипты через -T прямо из SDK** — ноль копий. При смене модели
   в пределах серии меняется только `STM32_MODEL` + путь линкера в
   `bsp/stm32/CMakeLists.txt` (блок MODEL CONFIG).

## Что дальше (Этап 2)

- Перевод на C++17: hal::Gpio класс, -fno-exceptions -fno-rtti -fno-threadsafe-statics
- CMakePresets уже готовы; добавятся .vscode/{settings,launch}.json
- Cortex-Debug + SVD (`nrf52840.svd` уже в SDK; STM32F4 SVD — из ST или Keil pack)
- Segger RTT вместо программной задержки в delay_ms

## Частые грабли этого этапа (все пойманы при реальной сборке)

1. `cannot open linker script nrf_common.ld` — у nRF52840_xxaa.ld есть
   `INCLUDE "nrf_common.ld"`; лечится `-L modules/nrfx/mdk` (добавлено).
2. `sdk_config.h: No such file` — integration/nrfx/nrfx_config.h включает
   `<sdk_config.h>`; кладём минимальный в BSP (сделано).
3. `nrf_assert.h / nrf_error.h: No such file` — цепочка nrfx_glue.h →
   components/libraries/util, sdk_errors.h → components/drivers_nrf/nrf_soc_nosd
   (без SoftDevice!). Оба пути добавлены.
4. `uses VFP register arguments` — объектники с разным -mfloat-abi;
   флаги применяются глобально через add_compile_options(${BSP_CPU_FLAGS}).
5. `FLASH_LATENCY_5 undeclared` — живут в stm32f4xx_hal_flash_ex.h;
   включайте HAL_FLASH_MODULE_ENABLED и компилируйте hal_flash.c.
6. `stm32f4xx_hal_conf.h: No such file` — HAL ждёт конфиг с точным именем
   <серия>xx_hal_conf.h в include-пути (не «hal_conf.h» и не в SDK).
7. CubeF4 без `--recursive` = пустые Drivers/ → fatal error на первом include.
8. Официальный NordicSemiconductor/nrf5-sdk на GitHub удалён (404);
   полно древних туториалов ведут на него. Используем зеркало (см. .gitmodules).
9. `-Wl,-Map` в target_link_options INTERFACE попадает и в статические
   библиотеки — если видите «map file ignored», это нормально: линкер
   вызывается только для executable.
10. `objdump -S > file.lst` в add_custom_command не работает под Ninja
    (редирект не поддерживается VERBATIM-командами) — используем
    `bash -c "... > file"` (реализовано в корневом CMakeLists).
