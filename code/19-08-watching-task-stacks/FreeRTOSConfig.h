#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* The chip */
#define configCPU_CLOCK_HZ                      25000000
#define configTICK_RATE_HZ                      1000        /* one tick is 1 ms */
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configKERNEL_INTERRUPT_PRIORITY         255
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    64

/* The scheduler */
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configMAX_PRIORITIES                    5           /* 0 to 4 */
#define configMAX_TASK_NAME_LEN                 12
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               4
#define configTIMER_TASK_STACK_DEPTH            128
#define configTIMER_QUEUE_LENGTH                8
#define configUSE_EVENT_GROUPS                  1
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1

/* Memory */
#define configMINIMAL_STACK_SIZE                128         /* words, not bytes */
#define configTOTAL_HEAP_SIZE                   8192        /* bytes */
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0

/* Which functions are wanted */
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_eTaskGetState                   1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_uxTaskGetStackHighWaterMark     1

/* 0: do not look for full stacks. 1: compare the stack pointer. 2: also look
   at the last 16 bytes. The command line may choose. */
#ifndef configCHECK_FOR_STACK_OVERFLOW
#define configCHECK_FOR_STACK_OVERFLOW          2
#endif

/* If FreeRTOS finds something wrong, it calls this. */
void rtos_failed(const char *file, int line);
#define configASSERT(x) do { if (!(x)) { rtos_failed(__FILE__, __LINE__); } } while (0)

/* The names in our startup.c */
#define vPortSVCHandler     svc
#define xPortPendSVHandler  pendsv
#define xPortSysTickHandler systick

#endif
