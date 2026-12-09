#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stddef.h>
#include <stdint.h>

/*-----------------------------------------------------------
 * Application specific definitions for NXP S32K144 (Cortex-M4F @ 80 MHz)
 * FreeRTOS 10.5.1 + S32K1 RTD 2.0.0+
 *----------------------------------------------------------*/

#define configCPU_CLOCK_HZ                          ( 80000000UL )
#define configTICK_RATE_HZ                          ( ( TickType_t ) 1000U )
#define configMAX_PRIORITIES                        ( 7 )
#define configMINIMAL_STACK_SIZE                    ( ( uint16_t ) 96U )
#define configMAX_TASK_NAME_LEN                     ( 16 )
#define configUSE_16_BIT_TICKS                      ( 0 )
#define configIDLE_SHOULD_YIELD                     ( 1 )

/* Scheduling & Synchronization */
#define configUSE_PREEMPTION                        ( 1 )
#define configUSE_TIME_SLICING                      ( 1 )
#define configUSE_MUTEXES                           ( 1 )
#define configUSE_RECURSIVE_MUTEXES                 ( 0 )
#define configUSE_COUNTING_SEMAPHORES               ( 1 )
#define configUSE_TASK_NOTIFICATIONS                ( 1 )
#define configTASK_NOTIFICATION_ARRAY_ENTRIES       ( 1 )
#define configQUEUE_REGISTRY_SIZE                   ( 4 )
#define configUSE_QUEUE_SETS                        ( 0 )
#define configENABLE_BACKWARD_COMPATIBILITY         ( 0 )

/* Memory allocation: heap_4.c inside S32K144 SRAM bank (12 KB) */
#define configSUPPORT_STATIC_ALLOCATION             ( 0 )
#define configSUPPORT_DYNAMIC_ALLOCATION            ( 1 )
#define configTOTAL_HEAP_SIZE                       ( ( size_t ) 12288U )
#define configAPPLICATION_ALLOCATED_HEAP            ( 0 )

/* Software timers disabled to save RAM & avoid Timer Daemon TCB/stack */
#define configUSE_TIMERS                            ( 0 )
#define configTIMER_TASK_PRIORITY                   ( 2 )
#define configTIMER_QUEUE_LENGTH                    ( 4 )
#define configTIMER_TASK_STACK_DEPTH                ( configMINIMAL_STACK_SIZE )

/* Safety hooks & runtime diagnostics */
#define configUSE_IDLE_HOOK                         ( 0 )
#define configUSE_TICK_HOOK                         ( 0 )
#define configCHECK_FOR_STACK_OVERFLOW              ( 2 )
#define configUSE_MALLOC_FAILED_HOOK                ( 1 )
#define configUSE_DAEMON_TASK_STARTUP_HOOK          ( 0 )
#define configGENERATE_RUN_TIME_STATS               ( 0 )
#define configUSE_TRACE_FACILITY                    ( 1 )
#define configUSE_STATS_FORMATTING_FUNCTIONS        ( 0 )
#define configRECORD_STACK_HIGH_ADDRESS             ( 1 )

/* Co-routines unused */
#define configUSE_CO_ROUTINES                       ( 0 )
#define configMAX_CO_ROUTINE_PRIORITIES             ( 2 )

/* Cortex-M4F FPU support */
#define configENABLE_FPU                            ( 1 )
#define configENABLE_MPU                            ( 0 )

/*-----------------------------------------------------------
 * Cortex-M4 NVIC Priority Configuration (S32K144 = 4 priority bits: 0..15)
 * Any ISR calling FreeRTOS ...FromISR() APIs MUST have NVIC priority >= 5.
 *----------------------------------------------------------*/
#ifdef __NVIC_PRIO_BITS
    #define configPRIO_BITS                         __NVIC_PRIO_BITS
#else
    #define configPRIO_BITS                         4
#endif

#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY     0x0FU
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 0x05U

#define configKERNEL_INTERRUPT_PRIORITY             ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY        ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* Normal assert() semantics without pulling stdio */
void App_AssertCalled( const char *file, int line );
#define configASSERT( x )                           if( ( x ) == 0 ) { App_AssertCalled( __FILE__, __LINE__ ); }

/* Optional API function inclusion */
#define INCLUDE_vTaskPrioritySet                    1
#define INCLUDE_uxTaskPriorityGet                   1
#define INCLUDE_vTaskDelete                         0
#define INCLUDE_vTaskCleanUpResources               0
#define INCLUDE_vTaskSuspend                        1
#define INCLUDE_vTaskDelayUntil                     1
#define INCLUDE_vTaskDelay                          1
#define INCLUDE_xTaskGetSchedulerState              1
#define INCLUDE_xTaskGetCurrentTaskHandle           1
#define INCLUDE_uxTaskGetStackHighWaterMark         1
#define INCLUDE_xTaskGetIdleTaskHandle              1
#define INCLUDE_eTaskGetState                       1
#define INCLUDE_xEventGroupSetBitFromISR            1
#define INCLUDE_xTimerPendFunctionCall              0
#define INCLUDE_xTaskAbortDelay                     0
#define INCLUDE_xTaskGetHandle                      0
#define INCLUDE_xTaskResumeFromISR                  1

/* CMSIS startup_S32K144.S vector handler mapping */
#ifndef UNIT_TEST
    #define vPortSVCHandler                         SVC_Handler
    #define xPortPendSVHandler                      PendSV_Handler
    #define xPortSysTickHandler                     SysTick_Handler
#endif

#endif /* FREERTOS_CONFIG_H */
