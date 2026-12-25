#!/usr/bin/env bash
# ==============================================================================
# Headless-регенерация CubeMX-проекта из bsp/stm32/cubemx/stm32f407vg.ioc
# (Этап 3: CubeMX-слой — только периферия; ядро FreeRTOS шаблона CubeMX
#  НЕ управляет — см. комментарий в .ioc).
#
# Требует установленный STM32CubeMX. Примеры:
#   Linux:   CUBEMX=/opt/st/STM32CubeMX/STM32CubeMX bash scripts/run_cubemx.sh
#   Windows: CUBEMX="C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeMX.exe"
#
# Первую генерацию надёжнее сделать в GUI: открыть .ioc, указать
# Project Location = <репозиторий>/bsp/stm32/cubemx/generated, Generate Code —
# путь сохранится в .ioc, дальше этот скрипт повторяет генерацию без GUI.
# Каталог generated/ в .gitignore (источник правды — .ioc в репозитории).
# ==============================================================================
set -euo pipefail

CUBEMX="${CUBEMX:-STM32CubeMX}"
cd "$(dirname "$0")/.."

IOC="bsp/stm32/cubemx/stm32f407vg.ioc"
[[ -f "$IOC" ]] || { echo "ОШИБКА: не найден $IOC"; exit 1; }
command -v "$CUBEMX" >/dev/null 2>&1 || { echo "ОШИБКА: STM32CubeMX не найден; задайте CUBEMX=<путь к STM32CubeMX>"; exit 1; }

SCRIPT=$(mktemp /tmp/cubemx-XXXXXX.txt)
trap 'rm -f "$SCRIPT"' EXIT
{
    echo "config load $(pwd)/$IOC"
    echo "project generate"
    echo "exit"
} > "$SCRIPT"

echo ">>> CubeMX headless: $CUBEMX -q $SCRIPT"
"$CUBEMX" -q "$SCRIPT"
echo "OK: проект сгенерирован в bsp/stm32/cubemx/ (каталог generated/)"
