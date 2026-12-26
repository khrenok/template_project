# Универсальный embedded-шаблон: nRF52840 + STM32F407 + FreeRTOS

Бизнес-логика в `src/` не знает, на каком MCU она запущена. Смена целевого
контроллера — переключение пресета CMake. SDK подключены как git-submodule,
startup/линкеры используются напрямую из SDK без копирования. Логи — только
SEGGER RTT (никаких UART-логов и semihosting'а). Этап 3: бизнес-логика
работает поверх FreeRTOS-Kernel, отладка — через Black Magic Probe.

## Конфигурация стенда

| Параметр | Значение |
|---|---|
| nRF52840 | плата ProMicro-формата (Nice Nano: LED P0.15), без SoftDevice, GPIO через nrfx HAL |
| STM32 | STM32F407VGT6, стенд STM32F4-Discovery (зелёный LED PD12), HAL из CubeF4 |
| RTOS | FreeRTOS-Kernel **V11.3.3** (сабмодуль), порт ARM_CM4F, тик 1 кГц, heap_4 16 КБ |
| Режим | FreeRTOS во всех пресетах; bare-metal-эталон: `-DUSE_FREERTOS=OFF` |
| C++ | C++17 (`-fno-exceptions -fno-rtti -fno-threadsafe-statics`) |
| Логи | только SEGGER RTT, up-буфер 0 (`hal::rtt_printf`) |
| Отладчик | Black Magic Probe — один на оба стенда (прямой GDB `target extended-remote`, без OpenOCD/st-util/JLinkGDBServer) |

## Структура

```
template_project/
├── CMakeLists.txt               # корень: TARGET -> выбор BSP, FreeRTOS, RTT, пост-билд
├── CMakePresets.json            # 5 пресетов + 5 workflow (4 RTOS + S140-слот)
├── cmake/
│   └── arm-none-eabi-gcc.cmake  # тулчейн (gcc+g++ ищутся в PATH)
├── .vscode/                     # Этапы 2-3: отладка через BMP, IntelliSense, задачи
│   ├── launch.json              #   4 конфигурации: nRF/STM32 × прошивка/attach
│   ├── tasks.json               #   build ×5, flash через BMP, cubemx regen
│   ├── c_cpp_properties.json    #   2 IntelliSense-конфигурации (с FreeRTOS-путями)
│   ├── settings.json            #   gdb-пути, ассоциации FreeRTOS-заголовков
│   └── extensions.json          #   Cortex-Debug, cpptools, CMake Tools, Serial Monitor
├── hal/include/                 # ПЛАТФОРМОНЕЗАВИСИМЫЕ интерфейсы
│   ├── hal_gpio.h               #   GPIO C-API (port, pin, dir, pull, level)
│   ├── hal_gpio.hpp             #   C++17: класс hal::Gpio (тонкая обёртка C-API)
│   ├── hal_rtt.hpp              #   C++17: hal::rtt_printf() + extern "C"-обёртка RTT
│   ├── bsp.h                    #   bsp_init()
│   └── bsp_led.h                #   BSP_LED1_PORT/PIN, BSP_CPU_HZ (из bsp_config.h)
├── bsp/
│   ├── nrf52840/                # nrfx HAL, старт из SDK
│   │   ├── FreeRTOSConfig.h     #   Этап 3: тик 64 МГц, 3 бита приоритетов NVIC
│   │   └── nrf52840_xxaa_s140.ld#   линк-скрипт S140-слота (FLASH ORIGIN 0x27000)
│   └── stm32/                   # Cube HAL, линкер из Projects
│       ├── FreeRTOSConfig.h     #   Этап 3: тик 168 МГц, 4 бита, HAL-тик на TIM6
│       └── cubemx/
│           └── stm32f407vg.ioc  #   Этап 3: CubeMX-опись стенда (TimeBase=TIM6)
├── src/
│   ├── main.cpp                 # FreeRTOS: blink + logger + queue (одинаково для обоих MCU)
│   ├── main_baremetal.cpp       # эталон Этапа 2 (-DUSE_FREERTOS=OFF)
│   └── freertos_hooks.cpp      # configASSERT / stack-overflow / malloc-failed
├── third_party/
│   └── segger_rtt/
│       └── SEGGER_RTT_Conf.h    # наш конфиг RTT (код RTT — из сабмодуля SDK, см. ниже)
├── sdk/                         # git submodules (см. .gitmodules)
│   ├── nrf5_sdk/                #   nRF5 SDK v17.1.0 (зеркало greenlsi) + SEGGER RTT 6.18a
│   ├── stm32_cube_f4/           #   STM32CubeF4 v1.28.0 (+2 вложенных сабмодуля)
│   └── freertos_kernel/         #   FreeRTOS-Kernel V11.3.3 (Этап 3)
└── scripts/
    ├── build_all.sh             # проверочная сборка всех 5 пресетов + размеры
    ├── flash_bmp.sh             # прошивка через BMP: gdb target extended-remote
    ├── run_cubemx.sh            # headless-регенерация CubeMX из .ioc
    └── download_svd.sh          # разовая загрузка STM32F407.svd для Cortex-Debug
```

## Быстрый старт

```bash
# 1) Клонировать с сабмодулями (5–10 минут, ~1.8 ГБ)
git clone --recursive https://github.com/khrenok/template_project.git template_project
cd template_project

# Если клонировали без --recursive:
git submodule update --init --recursive

# ВАЖНО: у CubeF4 есть вложенные сабмодули (HAL, cmsis_device_f4) —
# --recursive обязателен, иначе не будет startup_stm32f407xx.s и HAL.
# FreeRTOS-Kernel подтянется вместе с остальными (sdk/freertos_kernel).

# 2) Тулчейн: GNU Arm Embedded (arm-none-eabi-gcc + g++ + gdb). Удобнее всего
#    xPack GNU Arm Embedded (gcc/g++/binutils/gdb/newlib в одном архиве).
#    Плюс cmake>=3.25 и ninja.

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
| HAL-тик TIM6 | `Projects/STM32F4-Discovery/Examples/HAL/HAL_TimeBase_TIM/Src/stm32f4xx_hal_timebase_tim.c` (Этап 3) |

**Подводный камень линкера:** CubeF4 НЕ содержит GCC-линкер в CMSIS-пакете
(только startup). Рабочий линкер-скрипт для F407VG берём из примера Projects
(STM32CubeIDE-скрипты совместимы с arm-none-eabi-gcc). Он рассчитан на
1024КБ Flash / 128КБ RAM / 64КБ CCM — соответствует F407VGT6.

**Подводный камень сабмодулей:** `Drivers/STM32F4xx_HAL_Driver` и
`Drivers/CMSIS/Device/ST/STM32F4xx` — сами сабмодули CubeF4. Без
`--recursive` клон будет «пустым» и сборка упадёт на первом #include.

### FreeRTOS-Kernel V11.3.3 (sdk/freertos_kernel/)

| Файл | Путь в ядре |
|---|---|
| ядро | `tasks.c`, `list.c`, `queue.c` (в корне репозитория ядра) |
| порт CM4F | `portable/GCC/ARM_CM4F/` (port.c + portmacro.h) — SysTick, PendSV, SVC |
| куча | `portable/MemMang/heap_4.c` (куча — статический массив в .bss) |
| конфиг | НЕ в ядре: свой `FreeRTOSConfig.h` в каждом BSP (bsp/<target>/) |

Пин: тег **V11.3.3**, commit `89592801` — последний immutable release
FreeRTOS-Kernel на момент Этапа 3 (см. .gitmodules).

## Этап 3: FreeRTOS — архитектура

### Тик-разделение (ключевое решение)

| Источник тика | nRF52840 | STM32F407 |
|---|---|---|
| FreeRTOS-тик | SysTick (порт ARM_CM4F), 64 МГц | SysTick (порт ARM_CM4F), 168 МГц |
| HAL-тик | нет вообще (nRF5 SDK без HAL-тика) | **TIM6** (`stm32f4xx_hal_timebase_tim.c` из SDK переопределяет слабый `HAL_InitTick()`) |

Почему именно так: штатный порт ARM_CM4F живёт на SysTick — не пишем свой
порт. А HAL_GetTick() у STM32 обязан тикать и при работающем планировщике
(таймауты HAL_RCC/HAL_FLASH) — поэтому HAL-тик уезжает на TIM6 (стандартный
CubeMX-паттерн: SYS.TimeBase=TIM6). Приоритет прерывания TIM6 = 15
(TICK_INT_PRIORITY), HAL_IncTick() не зовёт FreeRTOS-API — под маску ядра
попадает безболезненно.

**Грабля, из-за которой timebase собирается ПРЯМЫМ объектом в executable, а
не в архив**: слабое определение `HAL_InitTick` живёт в том же объектнике
(stm32f4xx_hal.c.obj), что и вызов из `HAL_Init()` — ссылка «закрыта» ещё до
поиска по архивам, и член архива с сильным переопределением линкер не
подтянет: переопределение молча не сработает. У CubeMX эта проблема снята
тем, что timebase-файл лежит на уровне приложения (Core/Src) — мы делаем
так же через `BSP_EXE_SOURCES` (см. корневой CMakeLists).

### FreeRTOSConfig.h — в каждом BSP

Оба конфига самодостаточны (без общего include): разница только в частоте,
числе бит приоритетов NVIC и библиотечных приоритетах:

| | nRF52840 | STM32F407 |
|---|---|---|
| configCPU_CLOCK_HZ | 64 МГц | 168 МГц |
| configPRIO_BITS | 3 (8 уровней) | 4 (16 уровней) |
| configKERNEL_INTERRUPT_PRIORITY | 224 (0xE0) | 240 (0xF0) |
| configMAX_SYSCALL_INTERRUPT_PRIORITY | 64 (0x40) — ISR с прир. 0..1 без FromISR | 80 (0x50) — ISR с приор. 0..4 без FromISR |
| configTOTAL_HEAP_SIZE | 16 КБ (heap_4) | 16 КБ (heap_4) |

Включены хуки: `configASSERT` (vAssertCalled), переполнение стека (=2),
отказ malloc'а. Программные таймеры (`configUSE_TIMERS`) выключены — как
включить, написано в конфиге. Хуки реализованы в `src/freertos_hooks.cpp`
(extern "C", RTT-лог и осознанный стоп).

Хендлеры порта маппятся на CMSIS-имена векторов прямо в конфиге:
`vPortSVCHandler -> SVC_Handler`, `xPortPendSVHandler -> PendSV_Handler`,
`xPortSysTickHandler -> SysTick_Handler` (в startup'ах обеих SDK они слабые).

### Демо в src/ (одинаковое для обоих MCU)

- `blink` (приоритет 1, стек 256 слов): `hal::Gpio::toggle()` +
  `vTaskDelayUntil` (период без дрейфа фазы), шлёт событие в очередь;
- `logger` (приоритет 2, стек 512 слов): блокируется на `xQueueReceive`
  (portMAX_DELAY), печатает номер переключения, тик и остаток кучи heap_4;
- очередь длины 8 — производитель/потребитель без поллинга.

C++17-правила Этапа 2 сохранены: контекст приложения `s_ctx` — статический
объект с constexpr-инициализацией (постоянная инициализация: ни
`__libc_init_array`, ни guard-переменных; «динамических» глобальных
конструкторов в шаблоне нет по-прежнему).

### S140-слот (пресет nrf52840-s140)

Пресет линкует приложение с FLASH **ORIGIN = 0x27000** — место под MBR (0x0)
и SoftDevice S140 (до 0x27000, см. Release Notes S140 7.x). Без прошитого
S140 образ не стартует — это осознанный резерв под интеграцию BLE.
Скрипт — свой `bsp/nrf52840/nrf52840_xxaa_s140.ld` (структура идентична
SDK'шному). RAM пока отдаётся приложению целиком: при реальной интеграции
S140 поднять ORIGIN RAM до RAM-base из таблицы SoftDevice.

## Сборка (проверено; тулчейн: xPack GNU Arm Embedded GCC 13.2.1)

```
FreeRTOS (5 пресетов):
nrf52840-debug   : text=15872  data=28   bss=18020  → flash 15900 б
nrf52840-release : text=9740   data=28   bss=18020  → flash  9768 б
stm32-debug      : text=18272  data=32   bss=19480  → flash 18304 б
stm32-release    : text=12572  data=32   bss=19480  → flash 12604 б
nrf52840-s140    : = nrf52840-debug (линк с 0x27000)

bare-metal (-DUSE_FREERTOS=OFF, Debug):
nrf52840-baremetal: text=6976  data=16  bss=1340  → flash 6992 б  (байт-в-байт = Этап 2)
stm32-baremetal   : text=7500  data=20  bss=2732  → flash 7520 б  (байт-в-байт = Этап 2)

«Налог RTOS» (Debug): nRF +8908 б, STM32 +10784 б
(включая TIM6-таймбейс ~1 КБ у STM32; куча heap_4 16 КБ живёт в .bss, флеш не ест)
```

BSS вырос на ~16 КБ относительно Этапа 2 — это куча heap_4 (статический
массив `ucHeap[configTOTAL_HEAP_SIZE]` в .bss). Предупреждений в коде
проекта нет; линкер печатает стандартные заметки (не ошибки и не про ваш
код):

- `_read/_write/_lseek/_close is not implemented` — заглушки newlib из
  `-specs=nosys.specs`: в bare-metal их никто не реализует, это норма;
- `LOAD segment with RWX permissions` (только stm32) — binutils ≥2.39
  делает замечание CubeIDE-линкер-скрипту; для МК безвредно.

## Этап 2: C++17 + RTT (сохранено)

### Правила C++

- Вся бизнес-логика (`src/`) — C++17; BSP и SDK-код — чистый C.
  SDK-заголовки включаются ТОЛЬКО из `.c`-файлов BSP — `src/` их не видит.
  Заголовки FreeRTOS (тоже C) — под `extern "C" {}` в main.cpp/hooks.
- `-fno-exceptions -fno-rtti -fno-threadsafe-statics` — только для CXX,
  через генераторное выражение `$<COMPILE_LANGUAGE:CXX>`.
- Глобальных объектов с динамическими конструкторами нет: `__libc_init_array`
  остаётся пустым, `.init_array`/`.fini_array` не тратят ни байта.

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

## Этап 3: отладка через Black Magic Probe

Пробник один на оба стенда: BMP — это GDB-сервер прямо в прошивке пробника
(`target extended-remote`), OpenOCD / st-util / JLinkGDBServer НЕ нужны.

### VSCode (Cortex-Debug)

Конфигурации в `.vscode/launch.json`:

| Конфигурация | Что делает |
|---|---|
| `nRF52840 · BMP (прошивка + отладка)` | пересборка (preLaunchTask), прошивка, стоп на `main`, SVD из сабмодуля nRF5 SDK |
| `STM32F407 · BMP (прошивка + отладка)` | то же для STM32; SVD — один раз `bash scripts/download_svd.sh` |
| `nRF52840/STM32F407 · BMP (attach)` | подключение к уже работающему образу без прошивки |

Ключевые атрибуты (это важно — у BMP они отличаются от OpenOCD):

- `"servertype": "bmp"` — никакого GDB-сервера не запускается;
- **`"BMPGDBSerialPort"`** — GDB-порт пробника (НЕ `gdbTarget`, как у
  openocd!): Linux `/dev/ttyACM0` или `/dev/ttyBmpGdb`, Windows `COM3`,
  macOS `/dev/cu.usbmodem*`. Порт спрашивается при запуске (input
  `bmp_gdb_port`, дефолт `/dev/ttyACM0`);
- `powerOverBMP` (опционально, здесь не включён): `"enable"` — питать цель
  от пробника;
- gdb: `arm-none-eabi-gdb` (есть в xPack), пути — `cortex-debug.gdbPath.*`
  в settings.json.

### RTT при отладке через BMP

Cortex-Debug-шный `rttConfig` для `servertype: "bmp"` не применяется — RTT
у BMP устроен иначе: **прошивка пробника сама поллит control block в RAM
цели и стримит каналы на свой второй CDC-порт** (Linux:
`/dev/ttyBmpTarg`, Windows: COM-порт с бо́льшим номером; нужна прошивка BMP,
собранная с `ENABLE_RTT` — см. black-magic.org/docs/usage/rtt).

Как смотреть логи:

1. VSCode → Serial Monitor (расширение из extensions.json) → порт
   `/dev/ttyBmpTarg` (или второй COM), скорость — любая (CDC);
2. либо в gdb-консоли отладчика: `monitor rtt enable`, затем
   `monitor rtt status`; диапазон поиска RAM — `monitor rtt ram <start> <end>`,
   выбор каналов — `monitor rtt channel 0 1` (полный список команд:
   black-magic.org/docs/usage/rtt).

### Прошивка из командной строки

```bash
# nRF52840 (порт BMP: /dev/ttyACM0 по умолчанию):
bash scripts/flash_bmp.sh build/nrf52840-debug/nrf52840_blink.elf
# STM32F407:
bash scripts/flash_bmp.sh build/stm32-debug/stm32_blink.elf
# Windows: bash scripts/flash_bmp.sh <elf> COM3
```

Скрипт — это gdb в batch-режиме: `target extended-remote <порт>` →
`monitor swdp_scan` → `attach 1` → `load` → `monitor reset` → `detach`.
То же руками в любой gdb-сессии. Для nRF ProMicro-плат без отладчика
попрежнему работает UF2-bootloader (double-tap reset).

## Этап 3: CubeMX-слой

Файл `bsp/stm32/cubemx/stm32f407vg.ioc` — авторская CubeMX-опись стенда
(составлена по эталонным .ioc 6.x; первое открытие в GUI пересохранит её в
нормализованном виде — это ожидаемо):

- HSE 8 МГц → PLL M=8 N=336 P=2 → 168 МГц, APB1=/4, APB2=/2 — байт-в-байт
  совпадает с `bsp/stm32/bsp_stm32.c` (один источник правды — сверяйте при
  изменениях);
- PD12 = GPIO_Output (`BSP_LED1`), SWD PA13/PA14;
- **SYS.TimeBase = TIM6** — CubeMX сгенерирует тот же TIM6-таймбейс, что мы
  подключили вручную (см. «Тик-разделение»);
- `NVIC.Saved{Pendsv,Svcall,Systick}IrqHandlerGenerated=true` — CubeMX НЕ
  будет генерировать обработчики SVC/PendSV/SysTick в stm32f4xx_it.c
  (они принадлежат порту FreeRTOS);
- Middleware **FreeRTOS в CubeMX не включаем** — ядро шаблона это сабмодуль
  `sdk/freertos_kernel` с нашим FreeRTOSConfig.h; CubeMX управляет только
  периферией (иначе получили бы вторую копию ядра и два конфига).

Регенерация без GUI: `bash scripts/run_cubemx.sh` (CubeMX `-q script`:
`config load` → `project generate`; первую генерацию надёжнее сделать в
GUI, указав Project Location = `bsp/stm32/cubemx/generated`). Сгенерированный
проект (Makefile) в `.gitignore` — источник правды в репозитории только `.ioc`.
CMake-склейка с `generated/` — предмет Этапа 4.

## Архитектурные решения

1. **Целочисленный `port/pin` вместо указателей** — hal_gpio.h не тащит
   типы SDK, реализация маппит их в свои таблицы (NRF_GPIO_PIN_MAP / GPIOA..I).

2. **`bsp_config.h` в каждом BSP** — все параметры стенда (LED-пин, кварц,
   CPU_HZ) в одном месте. `hal/include/bsp_led.h` только проверяет их
   наличие через #error.

3. **ABI-флаги экспортируются в корень** (`BSP_CPU_FLAGS` через PARENT_SCOPE):
   -mcpu/-mfloat-abi обязательны ВСЕМ таргетам — и КОМПИЛЯЦИИ, и ЛИНКОВКЕ
   (add_compile_options + add_link_options): без ABI-флагов в команде
   линковки gcc берёт newlib/libgcc из softfp-multilib и линкер падает с
   "uses VFP register arguments" (грабля №18).

4. **Каждая SDK — отдельная статическая библиотека** (`bsp_*_sdk_extra`):
   их PUBLIC-include-пути видны через транзитивность, но НЕ смешиваются
   между nRF и STM32 пресетами (в каждой сборке активен только один BSP).

5. **Линкер-скрипты через -T прямо из SDK** — ноль копий. S140-слот —
   единственный собственный скрипт (nrf52840_xxaa_s140.ld), структура идентична
   SDK'шному.

6. **RTT: код из сабмодуля, конфиг — свой** — в репозитории только 3-КБ
   `SEGGER_RTT_Conf.h`; ~85 КБ SEGGER-кода не тиражируются (и лицензионно
   чище). Для STM32 RTT собирается из тех же файлов сабмодуля nrf5_sdk —
   форс-инклюд конфига обходят nordic-зависимости.

7. **extern "C" — на границе слоёв** — src (C++) → hal (C++-обёртки с
   extern "C" на C-заголовках, включая FreeRTOS.h/task.h/queue.h) → BSP
   (чистый C, SDK-заголовки изолированы в .c). Один ABI на весь образ.

8. **FreeRTOS: ядро — сабмодуль, конфиг — в BSP** (Этап 3): версия ядра
   запинена тегом V11.3.3; FreeRTOSConfig.h у каждого стенда свой
   (приоритеты NVIC/частота), ядро общее (порт ARM_CM4F + heap_4).

9. **Сильные переопределения слабых символов HAL — только прямым объектом
   в executable** (`BSP_EXE_SOURCES`): член архива линкер не подтянет, пока
   ссылка закрыта слабым определением внутри другого члена (грабля №16).

## Что дальше (Этап 4)

- Интеграция S140: MBR-forwarding, RAM-base из таблицы SoftDevice, пересмотр
  configMAX_SYSCALL_INTERRUPT_PRIORITY под требования SD, пресет с прошивкой S140.
- Tickless на nRF: RTC1-порт (низкое энергопотребление) вместо SysTick.
- CubeMX: CMake-склейка с `cubemx/generated/` (Core/Src как источник
  инициализации периферии поверх нашего BSP).
- Обработчики прерываний: GPIOTE/EXTI → платформонезависимые события hal
  (очереди FreeRTOS из ISR — FromISR-API уже разрешены приоритетами).

## Частые грабли (все пойманы реальной сборкой)

Этапы 1–2 (1–15) сохранены ниже; Этап 3 добавил 16–20.

1. `cannot open linker script nrf_common.ld` — у nrf52840_xxaa.ld есть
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
16. **Сильное переопределение слабого символа «в архиве» не работает.**
    STM32 HAL-тик на TIM6: сильный `HAL_InitTick` из
    stm32f4xx_hal_timebase_tim.c, собранный в static-библиотеку, НЕ
    вытесняет слабый из stm32f4xx_hal.c — вызов и слабое определение живут
    в одном hal.c.obj, линкер не ищет архив. Симптом тихий: HAL_IncTick нет
    в образе, TIM6_DAC_IRQHandler указывает на Default_Handler. Лечение:
    timebase — прямым объектом в executable (`BSP_EXE_SOURCES`), как у
    CubeMX (Core/Src).
17. **HAL_TIM требует больше, чем hal_tim.c.** (а) stm32f4xx_hal_tim.h
    использует типы DMA → в stm32f4xx_hal_conf.h нужен
    `HAL_DMA_MODULE_ENABLED` (сам hal_dma.c не линкуется, типы — только в
    заголовках); (б) HAL_TIM_IRQHandler зовёт слабые HAL_TIMEx_*-колбэки →
    без stm32f4xx_hal_tim_ex.c — undefined reference на этапе линковки.
18. **ABI-флаги обязаны быть и в КОМАНДЕ ЛИНКОВКИ.** `add_compile_options`
    на линкер не действует: если -mfloat-abi=hard отсутствует при линковке,
    gcc/g++ берёт newlib из дефолтной softfp-директории, и линкер падает
    "uses VFP register arguments, ... does not" на ПЕРВОМ ЖЕ линкуемом
    newlib-файле (у нас это случилось на _malloc_r из цепочки exit/stdio).
    В шаблоне флаги идут и через INTERFACE-опции BSP, и через
    `add_link_options(${BSP_CPU_FLAGS})` (страховка).
19. **Cortex-Debug + BMP: `BMPGDBSerialPort`, а не `gdbTarget`** (и не
    `interface`-подобные опции openocd). RTT через rttConfig у BMP НЕ
    работает: каналы стримит сама прошивка пробника на второй CDC-порт
    (`/dev/ttyBmpTarg` / старший COM), читается Serial Monitor'ом;
    из gdb — `monitor rtt enable/status/channel`.
20. **.ioc руками — осторожно с форматом**: Java-properties с экранированием
    (`\:`), ключи чувствительны; наша опись свёрена с реальными .ioc F407VG
    (TimeBase=TIM6: `NVIC.TimeBase`/`NVIC.TimeBaseIP` + виртуальный пин
    `VP_SYS_VS_tim6`; сохранение обработчиков FreeRTOS —
    `NVIC.Saved*IrqHandlerGenerated=true`). Первое открытие в CubeMX
    нормализует файл — диф будет шумным, это ожидаемо.
