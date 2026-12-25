# ==============================================================================
# bsp/stm32 — сборка BSP для STM32F407VGT6 (STM32CubeF4 v1.28.0)
#
# ПРИНЦИП: startup / system / HAL / CMSIS берём НАПРЯМУЮ из sdk/stm32_cube_f4
# (внутри него HAL и cmsis_device_f4 — это git-submodule, их надо инициализировать:
#  git submodule update --init sdk/stm32_cube_f4/Drivers/STM32F4xx_HAL_Driver
#  git submodule update --init sdk/stm32_cube_f4/Drivers/CMSIS/Device/ST/STM32F4xx)
# Линкер-скрипт:CubeF4 не кладёт GCC-линкер в CMSIS — берём готовый из Projects.
#
# Для смены серии/модели правьте ТОЛЬКО блок «MODEL CONFIG» ниже.
# ==============================================================================

set(STM32CUBE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../sdk/stm32_cube_f4 CACHE PATH "STM32CubeF4 root")
set(HAL_DRIVER_DIR   ${STM32CUBE_DIR}/Drivers/STM32F4xx_HAL_Driver)
set(CMSIS_DIR        ${STM32CUBE_DIR}/Drivers/CMSIS)
set(CMSIS_DEVICE_DIR ${CMSIS_DIR}/Device/ST/STM32F4xx)

# --- MODEL CONFIG (правьте при смене MCU) ----------------------------------------
set(STM32_MODEL      "STM32F407xx" CACHE STRING "Модель STM32 (используется в имени startup)")
set(STM32_FAMILY     "f4"         CACHE STRING "Семейство для имени файла конфига HAL")
set(STM32_CUBE_LINKER
    "${STM32CUBE_DIR}/Projects/STM32F4-Discovery/Examples/GPIO/GPIO_EXTI/STM32CubeIDE/STM32F407VGTX_FLASH.ld"
    CACHE FILEPATH "Линкер-скрипт из CubeF4 (GCC-совместимый)")

# --- Fail fast: проверка структуры SDK --------------------------------------------
foreach(_f
    ${CMSIS_DEVICE_DIR}/Source/Templates/gcc/startup_stm32f407xx.s
    ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_gpio.c
    ${STM32_CUBE_LINKER})
    if(NOT EXISTS ${_f})
        message(FATAL_ERROR
            "Не найден: ${_f}
             Проверьте: git submodule update --init --recursive sdk/stm32_cube_f4")
    endif()
endforeach()

# --- Конфигурация чипа -------------------------------------------------------------
set(STM32F407_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
)
# ABI-флаги видны корневому CMakeLists (применяются ко всем таргетам,
# чтобы объектники app_logic и BSP имели одинаковый ABI).
set(BSP_CPU_FLAGS ${STM32F407_FLAGS} PARENT_SCOPE)

# --- HAL + CMSIS как статическая библиотека (минимальный набор файлов) ---------------
# Минимум для blink: hal, rcc, rcc_ex, gpio, cortex (для HAL_Init/ NVIC priority).
set(STM32_HAL_SOURCES
    ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal.c
    ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_cortex.c
    ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_gpio.c
    ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_rcc.c
    ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_rcc_ex.c
    ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_pwr.c
    ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_pwr_ex.c
    ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_flash.c
    ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_flash_ex.c
)

add_library(bsp_stm32_sdk_extra STATIC
    ${CMSIS_DEVICE_DIR}/Source/Templates/gcc/startup_stm32f407xx.s
    ${CMSIS_DEVICE_DIR}/Source/Templates/system_stm32f4xx.c
    ${STM32_HAL_SOURCES}
)

# --- Этап 3: HAL-тик на TIM6 (тик-разделение с FreeRTOS) -------------------------
# FreeRTOS (порт ARM_CM4F) забирает SysTick => HAL-тик уезжает на TIM6.
#   stm32f4xx_hal_tim.c — драйвер TIM: кладём в bsp_stm32_sdk_extra (архив);
#   stm32f4xx_hal_timebase_tim.c — переопределяет СЛАБЫЙ HAL_InitTick() из
#     stm32f4xx_hal.c. ГРАБЛЯ: слабое определение живёт в том же объектнике,
#     что и вызов (hal.c.obj), поэтому ссылка «закрыта» ещё до поиска по
#     архивам — член архива с сильным символом линкер НЕ подтянет, и
#     переопределение молча не сработает. Лечение (как у CubeMX: файл уровня
#     Core/Src): timebase компилируется ПРЯМЫМ объектом в executable —
#     сильный символ всегда участвует в разрешении и побеждает слабый.
# USE_FREERTOS=OFF: ничего из этого не собирается, HAL-тик остаётся на SysTick.
if(USE_FREERTOS)
    set(STM32_TIM_TIMEBASE
        ${STM32CUBE_DIR}/Projects/STM32F4-Discovery/Examples/HAL/HAL_TimeBase_TIM/Src/stm32f4xx_hal_timebase_tim.c)
    if(NOT EXISTS ${STM32_TIM_TIMEBASE})
        message(FATAL_ERROR "Не найден ${STM32_TIM_TIMEBASE} — сабмодуль CubeF4 неполный?")
    endif()
    # hal_tim.c + hal_tim_ex.c: HAL_TIM_IRQHandler (его зовёт TIM6_DAC_IRQHandler
    # из timebase) ссылается на слабые HAL_TIMEx_*-колбэки из hal_tim_ex.c —
    # без него undefined reference при линковке образа.
    target_sources(bsp_stm32_sdk_extra PRIVATE
        ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_tim.c
        ${HAL_DRIVER_DIR}/Src/stm32f4xx_hal_tim_ex.c
    )
    # Прямой объект в образ: см. комментарий выше и add_executable в корне.
    set(BSP_EXE_SOURCES ${STM32_TIM_TIMEBASE} PARENT_SCOPE)
    message(STATUS "STM32: HAL-тик на TIM6 (SysTick -> FreeRTOS, USE_FREERTOS=ON)")
endif()

target_include_directories(bsp_stm32_sdk_extra SYSTEM PUBLIC
    ${CMSIS_DEVICE_DIR}/Include                       # stm32f407xx.h
    ${CMSIS_DIR}/Include                              # core_cm4.h
    ${HAL_DRIVER_DIR}/Inc                             # stm32f4xx_hal*.h
    ${CMAKE_CURRENT_SOURCE_DIR}                       # stm32f4xx_hal_conf.h (наш)
)

# HAL требует stm32f4xx_hal_conf.h рядом с include-путями; имя конфиг-заголовка
# зашито в include stm32f4xx_hal.h -> "stm32f4xx_hal_conf.h".
target_compile_definitions(bsp_stm32_sdk_extra PUBLIC
    STM32F407xx
    USE_HAL_DRIVER
    HSE_VALUE=8000000
)

target_compile_options(bsp_stm32_sdk_extra PRIVATE
    ${STM32F407_FLAGS}
    -Wall
    $<$<CONFIG:Debug>:-Og>
    $<$<CONFIG:MinSizeRel>:-Os>
)

# --- BSP-таргет ---------------------------------------------------------------------
add_library(bsp_stm32 STATIC
    hal_gpio.c
    bsp_stm32.c
)

target_include_directories(bsp_stm32 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}          # bsp_config.h
    ${CMAKE_SOURCE_DIR}/hal/include      # hal_gpio.h
)

target_link_libraries(bsp_stm32 PUBLIC bsp_stm32_sdk_extra)

target_compile_definitions(bsp_stm32 PUBLIC
    STM32F407xx
    USE_HAL_DRIVER
    $<$<CONFIG:Debug>:DEBUG>
    # BSP_CPU_HZ / BSP_LED1_* задаются в bsp_config.h (один источник правды)
)

target_compile_options(bsp_stm32 PRIVATE
    ${STM32F407_FLAGS}
    -Wall
    $<$<CONFIG:Debug>:-Og>
    $<$<CONFIG:MinSizeRel>:-Os>
)

# Линкер + map + gc-sections.
target_link_options(bsp_stm32 INTERFACE
    ${STM32F407_FLAGS}
    -T${STM32_CUBE_LINKER}
    -Wl,--gc-sections
    -Wl,-Map=${CMAKE_BINARY_DIR}/${TARGET}_blink.map
)
