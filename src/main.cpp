/**
 * @file main.cpp
 * @brief Этап 3: FreeRTOS-демо — задачи blink + logger + очередь между ними.
 *
 * Один и тот же код для nRF52840 и STM32F407: платформа выбирается пресетом
 * CMake; BSP подставляет BSP_LED1_PORT/PIN/BSP_CPU_HZ, ядро FreeRTOS и его
 * конфиг (FreeRTOSConfig.h выбранного BSP) — тоже.
 *
 * Что демонстрирует шаблон:
 *   - hal::Gpio / hal::rtt_printf из Этапа 2 (API не изменился);
 *   - периодическая задача: vTaskDelayUntil (без дрейфа фазы);
 *   - очередь как IPC: blink -> logger (производитель/потребитель);
 *   - контекст задач — на стеке main(), lifetime вечный: планировщик
 *     никогда не возвращается (а его стек — общий у idle/прерываний,
 *     поэтому сам объект лежит в static с constexpr-инициализацией).
 *
 * C++17 без exceptions/RTTI: задачные функции — обычные статические
 * C-ABI-совместимые; глобальных объектов с динамическими конструкторами нет.
 */
#include "hal_gpio.hpp"
#include "hal_rtt.hpp"
#include "bsp.h"
#include "bsp_led.h"

extern "C" {
/* Заголовки FreeRTOS — чистый C; vprintf-урок Этапа 2 (hal_rtt.hpp) здесь
 * применим полностью: включаем под extern "C", чтобы имена не манглились. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
}

namespace {

/* Событие «LED переключился» — летит из blink в logger по очереди. */
struct LedEvent {
    uint32_t   toggles;   /* номер переключения              */
    TickType_t tick;      /* тик планировщика в момент toggle */
};

/* Контекст приложения. hal::Gpio имеет constexpr-конструктор (без побочных
 * эффектов) => это постоянная инициализация: объект попадает в .data как
 * готовые байты, __libc_init_array и guard-переменные НЕ требуются (правило
 * шаблона «никаких динамических глобальных конструкторов» соблюдено).
 * Куча/очередь создаются в main() — после bsp_init(). */
struct AppContext {
    hal::Gpio    led;
    QueueHandle_t events;
};

/* constexpr-ctor => .data, без .init_array (см. комментарий выше). */
AppContext s_ctx{ { BSP_LED1_PORT, BSP_LED1_PIN }, nullptr };

constexpr uint32_t kBlinkPeriodMs  = 500;
constexpr uint32_t kEventQueueLen  = 8;

/* Задача 1: периодический blink (период без дрейфа) + событие в очередь.
 * xQueueSend с нулевым таймаутом: если logger не успевает — событие
 * теряется осознанно (blink важнее лога, блокироваться нельзя). */
void blink_task(void* pv)
{
    auto* ctx  = static_cast<AppContext*>(pv);
    uint32_t n = 0;
    TickType_t wake = xTaskGetTickCount();

    for (;;) {
        ctx->led.toggle();
        ++n;
        const LedEvent ev{ n, wake };
        (void)xQueueSend(ctx->events, &ev, 0);
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(kBlinkPeriodMs));
    }
}

/* Задача 2: потребитель. Блокируется на очереди (portMAX_DELAY) — не тратит
 * CPU, пока blink молчит; печатает состояние + остаток кучи heap_4. */
void logger_task(void* pv)
{
    auto* ctx = static_cast<AppContext*>(pv);

    hal::rtt_printf("[%s] FreeRTOS: планировщик запущен (heap free %u б)\n",
                    TEMPLATE_TARGET_NAME,
                    static_cast<unsigned>(xPortGetFreeHeapSize()));

    for (;;) {
        LedEvent ev;
        if (xQueueReceive(ctx->events, &ev, portMAX_DELAY) == pdTRUE) {
            hal::rtt_printf("[%s] LED toggle #%u @tick %u (heap free %u б)\n",
                            TEMPLATE_TARGET_NAME,
                            static_cast<unsigned>(ev.toggles),
                            static_cast<unsigned>(ev.tick),
                            static_cast<unsigned>(xPortGetFreeHeapSize()));
        }
    }
}

} /* namespace */

int main()
{
    /* Инициализация BSP: тактирование; на STM32 здесь же HAL-тик уезжает
     * на TIM6 (stm32f4xx_hal_timebase_tim.c), освобождая SysTick для FreeRTOS. */
    bsp_init();

    s_ctx.led.init(HAL_GPIO_DIR_OUTPUT, HAL_GPIO_PULL_NONE, HAL_GPIO_LEVEL_LOW);
    s_ctx.events = xQueueCreate(kEventQueueLen, sizeof(LedEvent));
    if (s_ctx.events == nullptr) {
        /* Не должно случиться (heap_4 = 16 КБ); хук malloc уже отработал бы. */
        hal::rtt_printf("[%s] xQueueCreate failed\n", TEMPLATE_TARGET_NAME);
        for (;;) { }
    }

    hal::rtt_printf("[%s] Этап 3: FreeRTOS + C++17 (blink + logger + queue)\n",
                    TEMPLATE_TARGET_NAME);

    /* Стеки — в словах StackType_t (uint32_t): blink 1 КБ, logger 2 КБ.
     * Приоритеты: logger (2) выше blink (1); idle = 0. */
    (void)xTaskCreate(blink_task,  "blink",  256, &s_ctx, 1, nullptr);
    (void)xTaskCreate(logger_task, "logger", 512, &s_ctx, 2, nullptr);

    vTaskStartScheduler();

    /* Сюда не попадаем: планировщик не возвращается. Если всё же вернулся —
     * память под задачи закончилась (хук malloc уже сообщил в RTT). */
    hal::rtt_printf("[%s] ПЛАНИРОВЩИК ВЕРНУЛСЯ — фатально\n", TEMPLATE_TARGET_NAME);
    for (;;) { }
}
