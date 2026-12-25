# Универсальный embedded-шаблон: nRF52840 + STM32F407

Бизнес-логика в `src/` не знает, на каком MCU она запущена. Смена целевого
контроллера — переключение пресета CMake. SDK подключены как git-submodule,
startup/линкеры используются напрямую из SDK без копирования. Логи — только
SEGGER RTT (никаких UART-логов и semihosting'а).

## Конфигурация стенда

| Параметр | Значение |
|---|---|
| nRF52840 | плата ProMicro-формата (Nice Nano: LED P0.15), без SoftDevice, GPIO через nrfx HAL |
| STM32 | STM32F407VGT6, стенд STM32F4-Discovery (зелёный LED PD12), HAL из CubeF4 |
| Режим | bare-metal, C++17 (`-fno-exceptions -fno-rtti -fno-threadsafe-statics`) |
| Логи | только SEGGER RTT, up-буфер 0 (`hal::rtt_printf`) |

## Структура

```
template_project/
├── CMakeLists.txt               # корень: TARGET -> выбор BSP, RTT, пост-билд
├── CMakePresets.json            # 4 пресета + 4 workflow (configure+build)
├── cmake/
│   └── arm-none-eabi-gcc.cmake  # тулчейн (gcc+g++ ищутся в PATH)
├── .vscode/                     # Этап 2: отладка, IntelliSense, задачи сборки
│   ├── launch.json              #   nRF·J-Link+RTT | STM32·ST-Link(OpenOCD)+RTT | STM32·J-Link
│   ├── tasks.json               #   build <preset> x4 + build all (cmake --workflow)
│   ├── c_cpp_properties.json    #   2 IntelliSense-конфигурации: nrf52840 / stm32
│   ├── settings.json            #   gdb-пути, IntelliSense-дефолты
│   └── extensions.json          #   рекомендуемые расширения
├── hal/include/                 # ПЛАТФОРМОНЕЗАВИСИМЫЕ интерфейсы
│   ├── hal_gpio.h               #   GPIO C-API (port, pin, dir, pull, level)
│   ├── hal_gpio.hpp             #   C++17: класс hal::Gpio (тонкая обёртка C-API)
│   ├── hal_rtt.hpp              #   C++17: hal::rtt_printf() + extern "C"-обёртка RTT
│   ├── bsp.h                    #   bsp_init()
│   └── bsp_led.h                #   BSP_LED1_PORT/PIN, BSP_CPU_HZ (из bsp_config.h)
├── bsp/
│   ├── nrf52840/                # реализация для nRF52840 (nrfx HAL, старт из SDK)
│   └── stm32/                   # реализация для STM32F407 (Cube HAL, линкер из Projects)
├── src/
│   └── main.cpp                 # blink + RTT-лог — одинаковый для обоих MCU
├── third_party/
│   └── segger_rtt/
│       └── SEGGER_RTT_Conf.h    # наш конфиг RTT (код RTT — из сабмодуля SDK, см. ниже)
├── sdk/                         # git submodules (см. .gitmodules)
│   ├── nrf5_sdk/                #   nRF5 SDK v17.1.0 (зеркало greenlsi) + SEGGER RTT 6.18a
│   └── stm32_cube_f4/           #   STM32CubeF4 v1.28.0 (+2 вложенных сабмодуля)
└── scripts/
    ├── build_all.sh             # проверочная сборка всех 4 пресетов
    └── download_svd.sh          # разовая загрузка STM32F407.svd для Cortex-Debug
```

## Быстрый старт

```bash
# 1) Клонировать с сабмодулями (5–10 минут, ~1.7 ГБ)
git clone --recursive https://github.com/khrenok/template_project.git template_project
cd template_project

# Если клонировали без --recursive:
git submodule update --init --recursive

# ВАЖНО: у CubeF4 есть вложенные сабмодули (HAL, cmsis_device_f4) —
# --recursive обязателен, иначе не будет startup_stm32f407xx.s и HAL.

# 2) Тулчейн: GNU Arm Embedded (arm-none-eabi-gcc + g++). Удобнее всего
#    xPack GNU Arm Embedded — в одном архиве gcc/g++/arm-none-eabi-gdb/newlib
#    (gdb нужен Cortex-Debug). Плюс cmake>=3.25 и ninja.

# 3) Сборка — workflow-пресет (configure+build одной командой):
cmake --workflow --preset nrf52840-debug
cmake --workflow --preset stm32-debug
#    или все пресеты разом с проверкой размеров:
./scripts/build_all.sh

# 4) Результат в build/<preset>/: <target>_blink.elf/.bin/.hex/.map/.lst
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
| SEGGER RTT 6.18a | `external/segger_rtt/` (компилируется для ОБЕИХ таргетов, см. «RTT») |
| SVD для отладки | `modules/nrfx/mdk/nrf52840.svd` (подключён в .vscode/launch.json) |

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

## Сборка (проверено; тулчейн: xPack GNU Arm Embedded GCC 13.2.1)

```
nrf52840-debug   : text=6976  data=16   bss=1340  → flash 6992 б
nrf52840-release : text=3576  data=16   bss=1340  → flash 3592 б
stm32-debug      : text=7500  data=20   bss=2732  → flash 7520 б
stm32-release    : text=5524  data=20   bss=2732  → flash 5544 б
```

BSS вырос на ~1.3 КБ относительно Этапа 1 — это RTT up-буфер (1024 Б) и
дескрипторы. Предупреждений в коде проекта нет. Линкер печатает две
стандартные заметки (не ошибки и не про ваш код):

- `_read/_write/_lseek/_close is not implemented` — заглушки newlib из
  `-specs=nosys.specs`: в bare-metal их никто не реализует, это норма;
- `LOAD segment with RWX permissions` (только stm32) — binutils ≥2.39
  делает замечание CubeIDE-линкер-скрипту; для МК безвредно.

BSS у STM32 = стек+куча из линкер-скрипта (`_Min_Heap_Size=0x200 +
_Min_Stack_Size=0x400` в `_user_heap_stack`) + RTT-буферы; у nRF стек
задаёт линкер отдельно.

## Этап 2: C++17 + RTT + отладка в VSCode

### Правила C++ (приняты, чтобы образ не разбух)

- Вся бизнес-логика (`src/`) — C++17; BSP и SDK-код — остаются чистым C.
  SDK-заголовки включаются ТОЛЬКО из `.c`-файлов BSP — `src/` их не видит.
- `-fno-exceptions -fno-rtti -fno-threadsafe-statics` — только для CXX,
  через генераторное выражение `$<COMPILE_LANGUAGE:CXX>` (без него gcc
  предупреждает о C++-флагах на каждом C-файле).
- Глобальных объектов с конструкторами/деструкторами нет: `__libc_init_array`
  остаётся пустым, `.init_array`/`.fini_array` не тратят ни байта.
- C-код вызывается из C++ через `extern "C" { #include ... }`-обёртки:
  `hal_rtt.hpp` (+ вручную добавленный прототип `SEGGER_RTT_vprintf`,
  которого в SEGGER_RTT.h нет). C-API `hal_gpio.h` живёт отдельно — BSP
  на C им и пользуется.

### API

```cpp
#include "hal_gpio.hpp"
#include "hal_rtt.hpp"

hal::Gpio led(BSP_LED1_PORT, BSP_LED1_PIN);       // те же целые port/pin
led.init(HAL_GPIO_DIR_OUTPUT, HAL_GPIO_PULL_NONE, HAL_GPIO_LEVEL_LOW);
led.toggle();
hal::rtt_printf("[%s] toggle #%u\n", TEMPLATE_TARGET_NAME, n);  // RTT ch0
```

### RTT: откуда берётся код (и почему конфиг — наш)

RTT-код (6.18a) НЕ копируется в репозиторий — он уже в сабмодуле nRF5 SDK
(`sdk/nrf5_sdk/external/segger_rtt`) и кроссплатформенен: чистый Cortex-M,
без nRF-специфики, собирается для обоих таргетов. Оригинальный
`SEGGER_RTT_Conf.h` в SDK nordic-зависимый (`nordic_common.h`,
`app_util_platform.h`, `sdk_config.h`) — на STM32 это фатально. Наш конфиг
в `third_party/segger_rtt/` подставляется форс-инклюдом (`-include` в
CMakeLists): guard `SEGGER_RTT_CONF_H` срабатывает раньше, nordic-версия
пропускается по `#ifndef`. Критические секции — сохранение/запрет/
восстановление PRIMASK (inline-asm, без CMSIS-зависимостей).

### VSCode

Откройте корень проекта; VSCode предложит рекомендуемые расширения
(`extensions.json`): **Cortex-Debug**, **C/C++ (cpptools)**, **CMake Tools**.

| Что | Как |
|---|---|
| Сборка | Ctrl+Shift+B → `build all (4 presets)`, или отдельные задачи `build nrf52840-debug`/`-release`, `build stm32-debug`/`-release` (это `cmake --workflow --preset ...`, нужен cmake>=3.25) |
| IntelliSense | конфигурации `nrf52840` / `stm32` в `c_cpp_properties.json`, переключение — статус-бар C/C++; после первой сборки подтягиваются точные флаги из `build/<preset>/compile_commands.json` |
| Отладка nRF | `nRF52840 · J-Link + RTT`: нужен J-Link и ПО SEGGER; прошивает, останов на `main`, периферия из `nrf52840.svd` (сабмодуль), RTT-терминал Cortex-Debug открывается сам |
| Отладка STM32 | `STM32F407 · ST-Link (OpenOCD) + RTT`: onboard ST-Link Discovery, нужен OpenOCD (board/stm32f4discovery.cfg); SVD — один раз `bash scripts/download_svd.sh` (файл кладётся в `.vscode/svd/`, он в .gitignore) |
| Альтернатива | `STM32F407 · J-Link` — если под рукой только J-Link |

Перед каждым запуском отладки пресет автоматически пересобирается
(`preLaunchTask`). gdb: `arm-none-eabi-gdb` в PATH (в xPack он есть);
если нет — пропишите полный путь в `cortex-debug.gdbPath.*`.

RTT без отладчика — JLinkRTTViewer (устройство `nRF52840_xxAA` /
`STM32F407VG`, control block — Auto Detection, up-буфер 0).

## Прошивка

```bash
# nRF52840 (J-Link; на ProMicro-платах отладчика нет — внешний J-Link/BMP,
# либо bootloader: double-tap reset -> UF2)
JLinkExe -device nRF52840_xxAA -if SWD -speed 4000 -autoconnect 1
JLink> loadfile build/nrf52840-debug/nrf52840_blink.hex
JLink> r
JLink> g

# STM32F4-Discovery (ST-Link V2, onboard):
openocd -f board/stm32f4discovery.cfg 2>/dev/null || \
st-flash write build/stm32-debug/stm32_blink.bin 0x08000000
# или через J-Link так же, как nRF (device STM32F407VG)
```

## Архитектурные решения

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

6. **RTT: код из сабмодуля, конфиг — свой** — в репозитории только 3-КБ
   `SEGGER_RTT_Conf.h`; ~85 КБ SEGGER-кода не тиражируются (и лицензионно
   чище). Для STM32 RTT собирается из тех же файлов сабмодуля nrf5_sdk —
   форс-инклюд конфига обходят nordic-зависимости.

7. **extern "C" — на границе слоёв** — src (C++) → hal (C++-обёртки с
   extern "C" на C-заголовках) → BSP (чистый C, SDK-заголовки изолированы
   в .c). Один ABI на весь образ, ноль mangling-сюрпризов при линковке.

## Что дальше (Этап 3)

- FreeRTOS-Kernel как сабмодуль (`sdk/freertos_kernel`, V10.5.1 — блок уже
  прописан в .gitmodules закомментированным)
- `FreeRTOSConfig.h` в каждом BSP; tick-разделение: FreeRTOS-порт забирает
  SysTick, HAL-tick STM32 уходит на TIM6 (HAL_SetTickSource), у nRF
  SysTick отдаётся RTOS целиком
- Переадресация IRQ-handler'ов (GPIOTE/EXTI) и startup-таблиц
- CubeMX: `.ioc` в `bsp/stm32/ioc/`, генерация в `generated/`, пользовательский
  код в `user/` — разделение, чтобы не править generated руками
- Пресет под SoftDevice S140 (линк с offset 0x27000, MBR)

## Частые грабли (все пойманы реальной сборкой)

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
11. `SEGGER_RTT_Conf.h` из nRF5 SDK тянет `nordic_common.h`/
    `app_util_platform.h` — на STM32 это фатально. Лечится своим конфигом
    через `-include` (guard SEGGER_RTT_CONF_H отключает nordic-версию).
    Реализовано в корневом CMakeLists, блок «SEGGER RTT».
12. `SEGGER_RTT_vprintf` не объявлен в SEGGER_RTT.h (прототип живёт в .c) —
    из C++ без ручного прототипа внутри extern "C" получите mangling-ошибку
    линковки. Прототип добавлен в hal_rtt.hpp.
13. `-fno-exceptions` в add_compile_options «как есть» даёт на каждый C-файл
    предупреждение «valid for C++/ObjC++ but not for C» — только через
    `$<$<COMPILE_LANGUAGE:CXX>:...>`.
14. Предупреждения линкера `_read/_write/_lseek/_close not implemented` —
    это nosys-заглушки newlib, не код проекта (см. раздел «Сборка»).
15. `LOAD segment with RWX permissions` (stm32) — замечание binutils ≥2.39
    к CubeIDE-линкер-скрипту; безвредно, оставлено как есть.
