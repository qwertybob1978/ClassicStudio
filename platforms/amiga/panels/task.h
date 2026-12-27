#ifndef CMS_PANELS_TASK_H
#define CMS_PANELS_TASK_H

#include "FreeRTOS.h"

typedef enum { eRunning, eReady, eBlocked, eSuspended, eDeleted } eTaskState;

typedef struct {
    TaskHandle_t xHandle;
    const char *pcTaskName;
    UBaseType_t xTaskNumber;
    eTaskState eCurrentState;
    UBaseType_t uxCurrentPriority;
    unsigned long ulRunTimeCounter;
    unsigned long usStackHighWaterMark; /* unused stack, in 16-bit words as on DOS */
} TaskStatus_t;

/* stack_words: the DOS figure; a 68000 task gets four times that many bytes, twice over. */
BaseType_t xTaskCreate(TaskFunction_t function, const char *name, unsigned stack_words,
                       void *parameter, UBaseType_t priority, TaskHandle_t *handle);
void vTaskDelete(TaskHandle_t task);
void vTaskDelay(TickType_t ticks);
void vTaskStartScheduler(void);
void vTaskEndScheduler(void);
/* Nothing to do: no task is ever interrupted by another. */
/* Tasks only switch when they yield, so there is nothing to suspend. The count tells the music
 * player's vertical blank interrupt that the song is being changed and must be left alone. */
extern volatile int panels_suspended;
#define vTaskSuspendAll() (++panels_suspended)
#define xTaskResumeAll() (--panels_suspended, pdFALSE)
TickType_t xTaskGetTickCount(void);
void vTaskSetThreadLocalStoragePointer(TaskHandle_t task, int index, void *value);
void *pvTaskGetThreadLocalStoragePointer(TaskHandle_t task, int index);
UBaseType_t uxTaskGetSystemState(TaskStatus_t *status, UBaseType_t count,
                                 unsigned long *total_run_time);
TaskHandle_t xTaskGetIdleTaskHandle(void);

#endif
