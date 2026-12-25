/**
 * @file bsp_config.h (nRF52840)
 * @brief Конфиг стенда: плата и LED. ProMicro-клоны nRF52840 различаются
 *        пином LED, поэтому он здесь, а не в коде.
 *
 * Типичные варианты для ProMicro-подобных плат:
 *   Nice Nano          — P0.15
 *   nRFMicro / Puchi-B — P0.15 или P1.10 (смотрите схему своей ревизии!)
 *   Adafruit Feather   — P1.15 (синий)
 *
 * Выбранный ниже вариант — Nice Nano (LED на P0.15).
 */
#ifndef BSP_CONFIG_H
#define BSP_CONFIG_H

/* Платы ProMicro-формата: LED1 подключён к P0.15 (активен высокий). */
#define BSP_LED1_PORT      0u
#define BSP_LED1_PIN       15u

/* Bare-metal: внутренний LFCLK не нужен, HCLK = 64 МГц. */
#define BSP_CPU_HZ         64000000ul

#endif /* BSP_CONFIG_H */
