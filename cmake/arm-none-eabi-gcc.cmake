# ------------------------------------------------------------------------------
# Toolchain: GNU Arm Embedded GCC (arm-none-eabi)
# Используется через CMakePresets.json -> "toolchainFile".
# Не требует INCLUDE(CMakeSystemSpecificInitialize) и работает с CMake >= 3.20.
# ------------------------------------------------------------------------------
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# CC_TOOLCHAIN_PATH позволяет переопределить префикс тулчейна из пресета/окружения,
# не трогая этот файл. По умолчанию ищем arm-none-eabi-gcc в PATH.
if(NOT DEFINED CC_TOOLCHAIN_PATH)
    set(CC_TOOLCHAIN_PATH "" CACHE STRING "Директория с arm-none-eabi-gcc (пусто = искать в PATH)")
endif()

find_program(ARM_NONE_EABI_GCC arm-none-eabi-gcc HINTS ${CC_TOOLCHAIN_PATH} REQUIRED)
find_program(ARM_NONE_EABI_GXX arm-none-eabi-g++ HINTS ${CC_TOOLCHAIN_PATH} REQUIRED)
find_program(ARM_NONE_EABI_OBJCOPY arm-none-eabi-objcopy HINTS ${CC_TOOLCHAIN_PATH} REQUIRED)
find_program(ARM_NONE_EABI_OBJDUMP arm-none-eabi-objdump HINTS ${CC_TOOLCHAIN_PATH} REQUIRED)
find_program(ARM_NONE_EABI_SIZE arm-none-eabi-size HINTS ${CC_TOOLCHAIN_PATH} REQUIRED)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)   # без линковки при probe-сборке

set(CMAKE_C_COMPILER   ${ARM_NONE_EABI_GCC})
set(CMAKE_CXX_COMPILER ${ARM_NONE_EABI_GXX})
set(CMAKE_ASM_COMPILER ${ARM_NONE_EABI_GCC})
set(CMAKE_LINKER       ${ARM_NONE_EABI_GCC})          # линкует gcc, чтобы подтянуть libgcc/libc

set(CMAKE_EXECUTABLE_SUFFIX_C   .elf)
set(CMAKE_EXECUTABLE_SUFFIX_CXX .elf)
set(CMAKE_EXECUTABLE_SUFFIX_ASM .elf)

# Кэшируем пути к binutils для использования в билд-скриптах через генератор-выражения
set(ARM_OBJCOPY ${ARM_NONE_EABI_OBJCOPY} CACHE INTERNAL "")
set(ARM_OBJDUMP ${ARM_NONE_EABI_OBJDUMP} CACHE INTERNAL "")
set(ARM_SIZE    ${ARM_NONE_EABI_SIZE}    CACHE INTERNAL "")

# Свои флаги задаём в корневом CMakeLists; здесь только семейство CPU.
set(CMAKE_C_FLAGS_INIT      "-ffunction-sections -fdata-sections -fno-common")
set(CMAKE_CXX_FLAGS_INIT    "-ffunction-sections -fdata-sections -fno-common")
set(CMAKE_ASM_FLAGS_INIT    "")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-specs=nano.specs -specs=nosys.specs")
