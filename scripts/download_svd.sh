#!/usr/bin/env bash
# ==============================================================================
# Разовая загрузка SVD STM32F407 для Cortex-Debug (просмотр периферийных
# регистров при отладке). Кладёт файл в .vscode/svd/STM32F407.svd
# (каталог в .gitignore — в репозиторий не попадает).
#
# Источник: tinygo-org/stm32-svd — актуальное зеркало официальных SVD от ST
# (проверено: HTTP 200, ~1.4 МБ; тот же файл, что поставляется с STM32CubeIDE).
#
# nRF SVD отдельной загрузки НЕ требует: он уже внутри сабмодуля nRF5 SDK
# (sdk/nrf5_sdk/modules/nrfx/mdk/nrf52840.svd) и подключён в .vscode/launch.json.
#
# Использование: bash scripts/download_svd.sh
# ==============================================================================
set -euo pipefail
cd "$(dirname "$0")/.."

mkdir -p .vscode/svd
URL="https://raw.githubusercontent.com/tinygo-org/stm32-svd/main/svd/stm32f407.svd"

curl -fsSL -o .vscode/svd/STM32F407.svd "$URL"
echo "OK: .vscode/svd/STM32F407.svd ($(wc -c < .vscode/svd/STM32F407.svd) байт)"
echo "Перезапустите отладку в VSCode — периферия появится в дереве Cortex-Debug."
