#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>

#define configCPU_FAMILY_STM32F4          1u
#define configSUPPORT_DYNAMIC_ALLOCATION  1
#define configSUPPORT_STATIC_ALLOCATION   0

#define configUSE_TIME_SLICING            1
#define configCPU_CLOCK_HZ                ((unsigned long)168000000)
#define configTICK_RATE_HZ                ((TickType_t)1000)
#define configMAX_PRIORITIES              7
#define configMINIMAL_STACK_SIZE          ((uint16_t)256)
#define configMAX_TASK_NAME_LEN           16
#define configUSE_TRACE_FACILITY           0
#define configUSE_16_BIT_TICKS             0
#define configIDLE_SHOULD_YIELD            1
#define configUSE_IDLE_HOOK                1
#define configUSE_TICK_HOOK                1
#define configUSE_PREEMPTION               1
#define INCLUDE_xTaskDelayUntil             1

#define configPRIO_BITS                           4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY   0xf
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configKERNEL_INTERRUPT_PRIORITY     (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY     (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

#define configUSE_MUTEXES                 1
#define configUSE_COUNTING_SEMAPHORES     1
#define configUSE_RECURSIVE_MUTEXES       1
#define configSUSPEND_INTERRUPTS_IN_CRITICAL_SECTIONS 0

#define configQUEUE_REGISTRY_SIZE         10
#define configUSE_QUEUE_SETS              0

#define configUSE_CO_ROUTINES             0
#define configMAX_CO_ROUTINE_PRIORITIES   2

#define configUSE_TIMERS                  1
#define configTIMER_TASK_PRIORITY         (configMAX_PRIORITIES - 1)
#define configTIMER_TASK_STACK_DEPTH      (configMINIMAL_STACK_SIZE * 2)
#define configTIMER_QUEUE_LENGTH          10

#define configTASK_NOTIFICATION_ARRAY_ENTRIES 1

#define configAPPLICATION_ALLOCATED_HEAP   0
#define configTOTAL_HEAP_SIZE             ((size_t)(64 * 1024))

#define configCHECK_FOR_STACK_OVERFLOW     2
#define configCHECK_FOR_EXECUTABLE_ECHO    1

#define configUSE_STATS_FORMATTING_FUNCTIONS 0
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()
#define portGET_RUN_TIME_COUNTER_VALUE()   (0)

#define configUSE_NEWLIB_REENTRANT         0

#define vPortSVCHandler     SVC_Handler
#define xPortPendSVHandler  PendSV_Handler
#define xPortSysTickHandler SysTick_Handler

#endif
