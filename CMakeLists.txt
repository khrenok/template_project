# ==============================================================================
#  Универсальный embedded-шаблон: nRF52840 (nRF5 SDK) + STM32 (CubeF4)
#  Этап 1: bare-metal blink + Этап 2: C++17 (hal::Gpio), SEGGER RTT, VSCode-отладка
#  Этап 3: FreeRTOS-Kernel V11.3.3 (тик-разделение SysTick/TIM6), S140-слот, BMP.
#  Быстрая сборка: cmake --workflow --preset <nrf52840-debug|stm32-debug> (cmake>=3.25)
#  Сборка:
#    cmake --preset nrf52840-debug   && cmake --build build/nrf52840-debug
#    cmake --preset stm32-debug      && cmake --build build/stm32-debug
# ==============================================================================
cmake_minimum_required(VERSION 3.20)

project(embedded_template
    VERSION 0.3.0
    DESCRIPTION "Универсальный embedded-шаблон (nRF52840 + STM32F407 + FreeRTOS)"
    LANGUAGES C CXX ASM)

# --- Параметры командной строки ------------------------------------------------
# TARGET: nrf52840 | stm32  (проставляется пресетом)
if(NOT DEFINED TARGET)
    message(FATAL_ERROR "TARGET не задан. Используйте пресет: cmake --preset nrf52840-debug")
endif()
# Проверка значения TARGET: `if(TARGET)` в CMake зарезервировано для проверки
# существования таргета, поэтому сравниваем строку явно.
set(_tgt "${TARGET}")
if(NOT (_tgt STREQUAL "nrf52840" OR _tgt STREQUAL "stm32"))
    message(FATAL_ERROR "Неизвестный TARGET='${TARGET}'. Допустимо: nrf52840, stm32")
endif()

# FreeRTOS: все пресеты Этапа 3 собирают RTOS-вариант. Bare-metal-эталон
# Этапа 2 остаётся доступен вручную: cmake --preset <...> -DUSE_FREERTOS=OFF
# (тогда вместо src/main.cpp собирается src/main_baremetal.cpp).
option(USE_FREERTOS "Собрать с FreeRTOS (Этап 3)" OFF)

message(STATUS "=====================")
message(STATUS " TARGET      : ${TARGET}")
message(STATUS " USE_FREERTOS: ${USE_FREERTOS}")
message(STATUS "=====================")

# --- Общие настройки ------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# --- BSP: реализация hal/ для выбранного MCU ---------------------------------------
# Подключается ДО app_logic, чтобы app_logic получил PUBLIC include-пути и
# определения BSP (BSP_CPU_HZ, BSP_LED1_PORT, BSP_LED1_PIN) через target_link_libraries.
# BSP экспортирует INTERFACE-переменную BSP_CPU_FLAGS: одинаковые ABI-флаги
# (-mcpu -mthumb -mfloat-abi -mfpu) нужны ВСЕМ таргетам сборки, включая app_logic,
# иначе линкер откажется смешивать объектники с разными ABI (VFP register args).
add_subdirectory(bsp/${TARGET})

# Флаги CPU применяем ко ВСЕМ таргетам проекта (C, CXX, ASM) — один ABI на весь образ.
add_compile_options(${BSP_CPU_FLAGS})

# Те же ABI-флаги — на линковку образа. ГРАБЛЯ: add_compile_options на линкер
# не действует; если -mfloat-abi=hard отсутствует в КОМАНДЕ ЛИНКОВКИ,
# gcc/g++ подбирает multilib-библиотеки (newlib) из дефолтной softfp-директории
# и линкер падает: "uses VFP register arguments, ... does not".
add_link_options(${BSP_CPU_FLAGS})

# --- Этап 2: C++17 без исключений/RTTI -------------------------------------------
# Только для C++: генераторное выражение не даёт gcc ругаться на те же флаги в C.
# -fno-threadsafe-statics: single-core bare-metal, guard-переменные для static
# не нужны; на Этапе 3 (FreeRTOS) пересмотреть, если появятся static в задачах.
add_compile_options(
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>
)

# --- SEGGER RTT: код из сабмодуля nRF5 SDK, конфиг — наш --------------------------
# RTT-код НЕ копируется в репозиторий: он уже в сабмодуле nRF5 SDK
# (external/segger_rtt, RTT 6.18a) и полностью кроссплатформен (Cortex-M).
# Наш SEGGER_RTT_Conf.h в third_party/ обязателен: оригинальный конфиг в SDK
# включает nordic_common.h/app_util_platform.h/sdk_config.h и не собирается
# для STM32. Подмена через -include: guard SEGGER_RTT_CONF_H срабатывает
# раньше, nordic-конфиг пропускается по #ifndef. Критсекции — PRIMASK.
set(RTT_SRC_DIR ${CMAKE_SOURCE_DIR}/sdk/nrf5_sdk/external/segger_rtt)
set(RTT_CONF    ${CMAKE_SOURCE_DIR}/third_party/segger_rtt/SEGGER_RTT_Conf.h)
if(NOT EXISTS ${RTT_SRC_DIR}/SEGGER_RTT.c)
    message(FATAL_ERROR
        "Не найден ${RTT_SRC_DIR}/SEGGER_RTT.c — выполните:
         git submodule update --init sdk/nrf5_sdk")
endif()
add_library(segger_rtt STATIC
    ${RTT_SRC_DIR}/SEGGER_RTT.c
    ${RTT_SRC_DIR}/SEGGER_RTT_printf.c
)
target_include_directories(segger_rtt SYSTEM PUBLIC
    ${CMAKE_SOURCE_DIR}/third_party/segger_rtt   # наш конфиг — ищется первым
    ${RTT_SRC_DIR}                               # SEGGER_RTT.h из сабмодуля
)
target_compile_options(segger_rtt PRIVATE
    -include ${RTT_CONF}
)

# --- Этап 3: FreeRTOS-Kernel (сабмодуль sdk/freertos_kernel, тег V11.3.3) --------
# Порт portable/GCC/ARM_CM4F (тик на SysTick) + heap_4 (куча — статический
# массив в .bss, 16 КБ). Конфиг — FreeRTOSConfig.h выбранного BSP; он лежит
# в bsp/${TARGET}, поэтому путь добавлен в include-директории ядра.
# Прерывания (GPIOTE/EXTI и пр.) сюда не входят: их раскладывает BSP.
if(USE_FREERTOS)
    set(FREERTOS_DIR ${CMAKE_SOURCE_DIR}/sdk/freertos_kernel)
    if(NOT EXISTS ${FREERTOS_DIR}/tasks.c)
        message(FATAL_ERROR
            "Не найден ${FREERTOS_DIR}/tasks.c — выполните:
             git submodule update --init sdk/freertos_kernel")
    endif()
    add_library(freertos_kernel STATIC
        ${FREERTOS_DIR}/tasks.c
        ${FREERTOS_DIR}/list.c
        ${FREERTOS_DIR}/queue.c
        ${FREERTOS_DIR}/portable/GCC/ARM_CM4F/port.c
        ${FREERTOS_DIR}/portable/MemMang/heap_4.c
    )
    target_include_directories(freertos_kernel PUBLIC
        ${FREERTOS_DIR}/include
        ${FREERTOS_DIR}/portable/GCC/ARM_CM4F
        ${CMAKE_SOURCE_DIR}/bsp/${TARGET}   # FreeRTOSConfig.h выбранного BSP
    )
    target_compile_options(freertos_kernel PRIVATE -Wall)
endif()

# --- Платформонезависимая часть (бизнес-логика) ----------------------------------
# USE_FREERTOS=ON  -> src/main.cpp            (FreeRTOS: blink + logger + queue)
# USE_FREERTOS=OFF -> src/main_baremetal.cpp  (эталон Этапа 2, для A/B размеров)
if(USE_FREERTOS)
    set(APP_SOURCES src/main.cpp src/freertos_hooks.cpp)
else()
    set(APP_SOURCES src/main_baremetal.cpp)
endif()
add_library(app_logic STATIC
    ${APP_SOURCES}
)
# src/ ничего не знает о конкретном MCU: hal/*.h — общий интерфейс,
# а BSP поставляет реализацию + значения BSP_LED1_*/BSP_CPU_HZ.
target_include_directories(app_logic PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/hal/include
)
target_link_libraries(app_logic PUBLIC
    bsp_${TARGET}
    segger_rtt
)
if(USE_FREERTOS)
    # PUBLIC: заголовки FreeRTOS нужны всем src/*.cpp, а ядро должно попасть
    # в итоговый <target>_blink.elf через транзитивную линковку.
    target_link_libraries(app_logic PUBLIC freertos_kernel)
endif()
# TEMPLATE_TARGET_NAME — строка с именем таргета (для RTT-баннера и логов).
target_compile_definitions(app_logic PUBLIC
    TEMPLATE_TARGET_NAME="${TARGET}"
    $<$<CONFIG:Debug>:DEBUG>
)
target_compile_options(app_logic PRIVATE
    -Wall
    -Wextra
)

# --- Итоговый образ ----------------------------------------------------------------
# app_logic линкует bsp_${TARGET}; bsp_${TARGET} PUBLIC-линкует bsp_${TARGET}_sdk_extra
# (startup/system/HAL) — всё подтянется транзитивно, и Reset_Handler попадёт в образ.
#
# ${BSP_EXE_SOURCES} — файлы BSP, компилируемые ПРЯМЫМ объектом в образ (не в
# архив!). Сильные переопределения слабых символов (например, HAL_InitTick из
# stm32f4xx_hal_timebase_tim.c против слабого из stm32f4xx_hal.c) работают
# только так: член архива с сильным символом линкер не подтянет, пока ссылка
# «закрыта» слабым определением внутри другого члена архива.
add_executable(${TARGET}_blink.elf
    $<TARGET_OBJECTS:app_logic>
    ${BSP_EXE_SOURCES}
)
if(BSP_EXE_SOURCES)
    # Файл уровня образа получает те же флаги оптимизации/предупреждений,
    # что и BSP-библиотеки (у executable своих компиляций до этого не было).
    target_compile_options(${TARGET}_blink.elf PRIVATE
        -Wall
        $<$<CONFIG:Debug>:-Og>
        $<$<CONFIG:MinSizeRel>:-Os>
    )
endif()
set_target_properties(${TARGET}_blink.elf PROPERTIES
    OUTPUT_NAME ${TARGET}_blink
    SUFFIX .elf)

target_link_libraries(${TARGET}_blink.elf PRIVATE
    app_logic
)

# --- Пост-билд: size + .bin + .hex ---------------------------------------------------
# NB: ">"-редирект в add_custom_command с VERBATIM под Ninja не работает —
# поэтому вывод objdump уходит через -o-совместимую форму: shutil не нужен,
# objdump пишет в файл сам, если дать ему "> file" нельзя. Используем
# ${CMAKE_COMMAND} -E cat: objdump печатает в stdout, cat пишет в файл.
add_custom_command(TARGET ${TARGET}_blink.elf POST_BUILD
    COMMAND ${ARM_SIZE} $<TARGET_FILE:${TARGET}_blink.elf>
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${TARGET}_blink.elf>
            ${CMAKE_BINARY_DIR}/${TARGET}_blink.bin
    COMMAND bash -c "${CMAKE_OBJDUMP} -S $<TARGET_FILE:${TARGET}_blink.elf> >${CMAKE_BINARY_DIR}/${TARGET}_blink.lst"
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${TARGET}_blink.elf>
            ${CMAKE_BINARY_DIR}/${TARGET}_blink.hex
    COMMENT "Пост-билд: size, .bin, .lst, .hex для ${TARGET}"
)
