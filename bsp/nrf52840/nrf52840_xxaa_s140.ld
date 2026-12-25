/* Linker script to configure memory regions: приложение в слоте поверх S140.
 *
 * Этап 3 («S140-пресет», TEMPLATE_S140=ON): MBR (0x00000000..0x00001000) и
 * SoftDevice S140 7.x (занимает флеш до 0x27000, см. Release Notes S140)
 * резервируют начало флеша — приложение линкуется с 0x27000.
 *
 * Прошивается ПОСЛЕ S140; без прошитого SoftDevice образ не стартует
 * (осознанный резерв под Этап 4 — интеграцию S140/BLE).
 *
 * RAM пока отдаётся приложению целиком. Когда S140 реально заведём,
 * поднять ORIGIN до RAM-base из таблицы S140 (Release Notes SoftDevice:
 * RAM_START, зависит от включённых сервисов).
 *
 * Структура повторяет modules/nrfx/mdk/nrf52840_xxaa.ld из SDK,
 * отличается только регион FLASH. */
SEARCH_DIR(.)
GROUP(-lgcc -lc -lnosys)

MEMORY
{
  FLASH (rx) : ORIGIN = 0x27000, LENGTH = 0x100000 - 0x27000
  EXTFLASH (rx) : ORIGIN = 0x12000000, LENGTH = 0x8000000
  RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 0x40000
  CODE_RAM (rwx) : ORIGIN = 0x800000, LENGTH = 0x40000
}

INCLUDE "nrf_common.ld"
