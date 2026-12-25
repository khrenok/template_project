/**
 * @file FreeRTOSConfig.h (nRF52840, порт FreeRTOS ARM_CM4F)
 * @brief Конфигурация FreeRTOS-Kernel V11.3.3 для Этапа 3.
 *
 * Тик-разделение (решение Этапа 3):
 *   - SysTick -> целиком FreeRTOS (штатный порт portable/GCC/ARM_CM4F);
 *   - отдельного HAL-тика у nRF5 SDK нет — конфликтов не возникает.
 * Память: heap_4 (portable/MemMang), куча лежит в .bss статическим массивом.
 *
 * Хендлеры порта маппятся на CMSIS-имена векторов gcc_startup_nrf52840.S
 * (там они слабые): vPortSVCHandler -> SVC_Handler, и т.д.
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>
#include <stddef.h>

/* --- Тактирование ------------------------------------------------------------
 * nRF52840 стартует на 64 МГц без внешних кварцев (SystemInit из SDK,
 * см. bsp_nrf52840.c). Дублируем значение осознанно: FreeRTOS требует константу.
 * SysTick тактируется от ядра (счётчик тот же, что и CPU). */
#define configCPU_CLOCK_HZ                     ( 64000000UL )
#define configSYSTICK_CLOCK_HZ                 configCPU_CLOCK_HZ

/* --- Ядро ------------------------------------------------------------------- */
#define configUSE_PREEMPTION                    1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configUSE_TICKLESS_IDLE                 0    /* Этап 4+: RTC-tickless на nRF */
#define configTICK_RATE_HZ                      ( ( TickType_t ) 1000 )
#define configMAX_PRIORITIES                    ( 5 )
#define configMINIMAL_STACK_SIZE                ( ( uint16_t ) 128 )
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 16 * 1024 ) )
#define configMAX_TASK_NAME_LEN                 ( 16 )
#define configUSE_16_BIT_TICKS                  0
#define configSTACK_DEPTH_TYPE                  uint32_t
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_TIME_SLICING                  1
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 0

/* --- IPC -------------------------------------------------------------------- */
#define configUSE_TASK_NOTIFICATIONS            1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES  1
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configQUEUE_REGISTRY_SIZE               0
#define configUSE_QUEUE_SETS                    0
#define configUSE_NEWLIB_REENTRANT              0

/* --- Хуки ------------------------------------------------------------------- */
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configCHECK_FOR_STACK_OVERFLOW          2    /* -> vApplicationStackOverflowHook  */
#define configUSE_MALLOC_FAILED_HOOK            1    /* -> vApplicationMallocFailedHook */

/* --- Программные таймеры: выключены (минимальный образ) ----------------------
 * Включить = добавить timers.c в CMakeLists + раскомментировать блок:
 *   configUSE_TIMERS 1, configTIMER_TASK_PRIORITY (configMAX_PRIORITIES-1),
 *   configTIMER_QUEUE_LENGTH 10, configTIMER_TASK_STACK_DEPTH 256.            */
#define configUSE_TIMERS                        0

/* --- Статистика/трейс: выключены --------------------------------------------- */
#define configGENERATE_RUN_TIME_STATS           0
#define configUSE_TRACE_FACILITY                0
#define configUSE_STATS_FORMATTING_FUNCTIONS    0

/* --- Какие API собирать (INCLUDE_*) ------------------------------------------- */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                      1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_eTaskGetState                   1

/* --- Приоритеты прерываний NVIC (nRF52840: 3 реализованных бита, 0 = высший) --
 * ISR с приоритетом 0..1 НЕ маскируются ядром: там запрещены FromISR-API.
 * ISR с приоритетом 2..7 обязаны звать только *FromISR-варианты.
 * Захватываем в 2 << 5 = 64 (0x40): запас под будущий S140 (у него свои клаймы
 * на приоритеты — при интеграции SoftDevice пересмотреть эту константу). */
#define configPRIO_BITS                               3
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY       7
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY  2
#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )        /* 224 */
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )   /*  64 */

/* --- Имена векторов из gcc_startup_nrf52840.S (там слабые определения) ------- */
#define vPortSVCHandler                          SVC_Handler
#define xPortPendSVHandler                       PendSV_Handler
#define xPortSysTickHandler                      SysTick_Handler

/* --- configASSERT ------------------------------------------------------------
 * Реализация — src/freertos_hooks.cpp (extern "C", RTT-лог и стоп). */
#ifdef __cplusplus
extern "C" {
#endif
void vAssertCalled( const char *file, int line );
#ifdef __cplusplus
}
#endif
#define configASSERT( x ) \
    do { if( ( x ) == 0 ) { vAssertCalled( __FILE__, __LINE__ ); } } while( 0 )

#endif /* FREERTOS_CONFIG_H */
