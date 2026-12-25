/**
 * @file sdk_config.h (nRF52840)
 * @brief Минимальный конфиг nrfx для bare-metal blink.
 *
 * nrfx_config.h (sdk/nrf5_sdk/integration/nrfx/nrfx_config.h) подключает
 * этот файл первым делом — в примерах SDK он берётся из
 * examples/peripheral/.../config/sdk_config.h, но у нас он свой, в BSP.
 *
 * Правило: включаем только драйверы, которые реально используются.
 * Для blink nrfx-драйверы не нужны вовсе — GPIO идёт через hal/nrf_gpio.h,
 * которому нужны только NRFX_GPIO_ENABLED-зависимые define... на самом деле
 * nrf_gpio.h вообще не требует sdk_config (это чистый HAL). Поэтому здесь
 * заглушка с общими ручками, которые полезны сразу:
 */
#ifndef SDK_CONFIG_H
#define SDK_CONFIG_H

/* Частота ядра — используется рядом драйверов в их дефолтах. */
#define NRFX_COREDEP_DEFAULT_IRQ_PRIORITY 6

/* log disabled: bare-metal blink без NRF_LOG. */
#define NRF_LOG_ENABLED 0

/*app_timer не используется в Этапе 1 (расходим SysTick по плану Этапа 3).*/
#define APP_TIMER_ENABLED 0

#endif /* SDK_CONFIG_H */
