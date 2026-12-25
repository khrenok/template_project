/**
 * @file freertos_hooks.cpp
 * @brief Хуки FreeRTOS: configASSERT, переполнение стека, отказ malloc'а.
 *
 * Политика шаблона: во всех трёх случаях печатаем диагностику в RTT
 * (единственный канал логов) и останавливаемся. В отладчике видно место
 * останова; без отладчика — молчаливый стоп, LED замирает (лучше, чем
 * «зонд» продолжил работать с непредсказуемым состоянием).
 *
 * Ядро (C) вызывает их по C-ABI: определения под extern "C".
 */
#include "hal_rtt.hpp"

extern "C" {
#include "FreeRTOS.h"
#include "task.h"
}

extern "C" {

/** configASSERT (см. FreeRTOSConfig.h выбранного BSP). */
void vAssertCalled(const char* file, int line)
{
    hal::rtt_printf("[%s] ASSERT: %s:%d\n", TEMPLATE_TARGET_NAME, file, line);
    taskDISABLE_INTERRUPTS();
    for (;;) {
        /* осознанный stop */
    }
}

/** configCHECK_FOR_STACK_OVERFLOW == 2: стек задачи продиагностирован. */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char* pcTaskName)
{
    (void)xTask;
    hal::rtt_printf("[%s] STACK OVERFLOW в задаче '%s'\n",
                   TEMPLATE_TARGET_NAME, pcTaskName);
    taskDISABLE_INTERRUPTS();
    for (;;) {
    }
}

/** configUSE_MALLOC_FAILED_HOOK == 1: heap_4 исчерпан. */
void vApplicationMallocFailedHook(void)
{
    hal::rtt_printf("[%s] MALLOC FAILED: configTOTAL_HEAP_SIZE исчерпан\n",
                    TEMPLATE_TARGET_NAME);
    taskDISABLE_INTERRUPTS();
    for (;;) {
    }
}

} /* extern "C" */
