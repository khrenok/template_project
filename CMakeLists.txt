# ==============================================================================
#  Универсальный embedded-шаблон: nRF52840 (nRF5 SDK) + STM32 (CubeF4)
#  Этап 1: bare-metal blink.
#  Сборка:
#    cmake --preset nrf52840-debug   && cmake --build build/nrf52840-debug
#    cmake --preset stm32-debug      && cmake --build build/stm32-debug
# ==============================================================================
cmake_minimum_required(VERSION 3.20)

project(embedded_template
    VERSION 0.1.0
    DESCRIPTION "Универсальный embedded-шаблон (nRF52840 + STM32F407)"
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

# --- Платформонезависимая часть (бизнес-логика) ----------------------------------
add_library(app_logic STATIC
    src/main.c
)
# src/ ничего не знает о конкретном MCU: hal/*.h — общий интерфейс,
# а BSP поставляет реализацию + значения BSP_LED1_*/BSP_CPU_HZ.
target_include_directories(app_logic PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/hal/include
)
target_link_libraries(app_logic PUBLIC
    bsp_${TARGET}
)
target_compile_definitions(app_logic PUBLIC
    $<$<CONFIG:Debug>:DEBUG>
)

# --- Итоговый образ ----------------------------------------------------------------
# app_logic линкует bsp_${TARGET}; bsp_${TARGET} PUBLIC-линкует bsp_${TARGET}_sdk_extra
# (startup/system/HAL) — всё подтянется транзитивно, и Reset_Handler попадёт в образ.
add_executable(${TARGET}_blink.elf
    $<TARGET_OBJECTS:app_logic>
)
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
