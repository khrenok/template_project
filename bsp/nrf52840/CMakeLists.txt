# ==============================================================================
# bsp/nrf52840 — сборка BSP для nRF52840 (nRF5 SDK v17.1.0)
#
# ПРИНЦИП: startup / system / линкер берём НАПРЯМУЮ из sdk/nrf5_sdk,
# ничего не копируя в bsp/. Только пути к SDK-файлам.
# ==============================================================================

set(NRF5_SDK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../sdk/nrf5_sdk CACHE PATH "nRF5 SDK root")

# --- Проверка структуры SDK (fail fast с понятной ошибкой) ---------------------
set(NRF_MDK_DIR   ${NRF5_SDK_DIR}/modules/nrfx/mdk)
set(NRF_HAL_DIR   ${NRF5_SDK_DIR}/modules/nrfx/hal)
set(NRF_NRFX_DIR  ${NRF5_SDK_DIR}/modules/nrfx)
set(NRF_SOC_DIR   ${NRF5_SDK_DIR}/modules/nrfx/soc)
set(NRF_INTEG_DIR ${NRF5_SDK_DIR}/integration/nrfx)
set(NRF_CMSIS_DIR ${NRF5_SDK_DIR}/components/toolchain/cmsis/include)   # core_cm4.h

if(NOT EXISTS ${NRF_MDK_DIR}/gcc_startup_nrf52840.S)
    message(FATAL_ERROR
        "Не найден ${NRF_MDK_DIR}/gcc_startup_nrf52840.S — проверьте, что SDK клонирован:
         git submodule update --init sdk/nrf5_sdk")
endif()

# --- Конфигурация чипа -----------------------------------------------------------
set(NRF52840_XXAA_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
)
# ABI-флаги видны корневому CMakeLists (применяются ко всем таргетам,
# чтобы объектники app_logic и BSP имели одинаковый ABI).
set(BSP_CPU_FLAGS ${NRF52840_XXAA_FLAGS} PARENT_SCOPE)

# --- Startup + system из SDK (отдельная статическая библиотека) -------------------
add_library(bsp_nrf52840_sdk_extra STATIC
    ${NRF_MDK_DIR}/gcc_startup_nrf52840.S
    ${NRF_MDK_DIR}/system_nrf52840.c
)

target_compile_options(bsp_nrf52840_sdk_extra PRIVATE ${NRF52840_XXAA_FLAGS})
target_compile_definitions(bsp_nrf52840_sdk_extra PRIVATE
    NRF52840_XXAA
    NRF52840
)
target_include_directories(bsp_nrf52840_sdk_extra SYSTEM PRIVATE
    ${NRF_MDK_DIR}
    ${NRF_CMSIS_DIR}
)

# --- BSP-таргет -------------------------------------------------------------------
add_library(bsp_nrf52840 STATIC
    hal_gpio.c
    bsp_nrf52840.c
)

# startup/system из SDK линкуются транзитивно (PUBLIC, не PRIVATE):
# иначе статическая библиотека bsp_nrf52840_sdk_extra не попадёт в образ
# и Reset_Handler окажется неопределён.
target_link_libraries(bsp_nrf52840 PUBLIC bsp_nrf52840_sdk_extra)

target_include_directories(bsp_nrf52840 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}          # bsp_config.h, sdk_config.h
    ${CMAKE_SOURCE_DIR}/hal/include      # hal_gpio.h, bsp.h, bsp_led.h
)

target_include_directories(bsp_nrf52840 SYSTEM PUBLIC
    ${NRF_MDK_DIR}                       # nrf52840.h, nrf52840_peripherals.h, compiler_abstraction.h
    ${NRF_HAL_DIR}                       # nrf_gpio.h
    ${NRF_NRFX_DIR}                      # nrfx.h (тянется из nrf_gpio.h)
    ${NRF_INTEG_DIR}                     # nrfx_config.h / nrfx_glue.h
    ${NRF_CMSIS_DIR}                     # core_cm4.h (CMSIS)
    ${NRF5_SDK_DIR}/components/libraries/util   # nrf_assert.h (тянется из nrfx_glue.h)
    ${NRF5_SDK_DIR}/components/libraries/log    # nrf_log.h - зависимости glue
    ${NRF5_SDK_DIR}/components/drivers_nrf/nrf_soc_nosd  # nrf_error.h (без SoftDevice)
)

target_compile_definitions(bsp_nrf52840 PUBLIC
    NRF52840_XXAA
    NRF52840
    $<$<CONFIG:Debug>:DEBUG>
)

target_compile_options(bsp_nrf52840 PRIVATE
    ${NRF52840_XXAA_FLAGS}
    -Wall
    $<$<CONFIG:Debug>:-Og>
    $<$<CONFIG:MinSizeRel>:-Os>
)

# Линкер-скрипт и map-файл — INTERFACE, потому что линкует executable-таргет.
# nrf52840_xxaa.ld содержит INCLUDE "nrf_common.ld", поэтому добавляем -L на MDK-директорию.
#
# TEMPLATE_S140=ON (пресет nrf52840-s140): приложение линкуется в слот поверх
# будущего SoftDevice S140 — FLASH ORIGIN = 0x27000 (MBR 0x0 + S140 до 0x27000).
# Скрипт nrf52840_xxaa_s140.ld — наш (рядом в bsp/), структура идентична SDK'шному
# (см. комментарий внутри про RAM-base при реальной интеграции S140).
set(TEMPLATE_S140 "OFF" CACHE BOOL "nRF52840: линк в слот поверх S140 (FLASH ORIGIN 0x27000)")
if(TEMPLATE_S140)
    set(NRF_LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/nrf52840_xxaa_s140.ld)
    message(STATUS "nRF52840: S140-слот, FLASH ORIGIN = 0x27000 (сначала прошить S140!)")
else()
    set(NRF_LINKER_SCRIPT ${NRF_MDK_DIR}/nrf52840_xxaa.ld)
endif()
target_link_options(bsp_nrf52840 INTERFACE
    ${NRF52840_XXAA_FLAGS}
    -T${NRF_LINKER_SCRIPT}
    -L${NRF_MDK_DIR}
    -Wl,--gc-sections
    -Wl,-Map=${CMAKE_BINARY_DIR}/${TARGET}_blink.map
)
