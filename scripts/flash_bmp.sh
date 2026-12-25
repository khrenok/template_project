#!/usr/bin/env bash
# ==============================================================================
# Прошивка через Black Magic Probe (Этап 3): ПРЯМОЙ GDB-диалог с пробником —
# target extended-remote. Никаких OpenOCD / st-flash / JLinkGDBServer.
# Один пробник — оба стенда (nRF52840 и STM32F407): меняется только ELF.
#
# Использование:
#   bash scripts/flash_bmp.sh <elf> [gdb-порт]
#     gdb-порт: Linux /dev/ttyACM0 или /dev/ttyBmpGdb, Windows COM3, macOS /dev/cu.usbmodem*
#     (по умолчанию /dev/ttyACM0)
#
# Требует arm-none-eabi-gdb (есть в xPack GNU Arm Embedded).
# ==============================================================================
set -euo pipefail

elf="${1:-}"
port="${2:-/dev/ttyACM0}"

command -v arm-none-eabi-gdb >/dev/null || { echo "ОШИБКА: arm-none-eabi-gdb не найден (есть в xPack)"; exit 1; }
[[ -n "$elf" && -f "$elf" ]] || { echo "ОШИБКА: ELF не найден: '$elf' (сначала соберите пресет)"; exit 1; }

arm-none-eabi-gdb -q -nx "$elf" \
    -ex 'set confirm off' \
    -ex 'set pagination off' \
    -ex "target extended-remote $port" \
    -ex 'monitor swdp_scan' \
    -ex 'attach 1' \
    -ex 'load' \
    -ex 'monitor reset' \
    -ex 'detach' \
    -ex 'quit'

echo "OK: $(basename "$elf") -> BMP ($port), плата перезапущена"
