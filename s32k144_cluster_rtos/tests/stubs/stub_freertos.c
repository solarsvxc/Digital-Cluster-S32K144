#include "semphr.h"
#include "event_groups.h"
#include "queue.h"
#include "task.h"

static int         s_dummy_mutex;
static int         s_dummy_eg[2];
static int         s_eg_idx = 0;
static EventBits_t s_eg_bits[2];
static int         s_dummy_queue;
static int         s_fail_next_take     = 0;
static uint32_t    s_lock_balance       = 0U;
static TickType_t  s_mock_tick          = 0U;
static int         s_task_create_cnt    = 0;
static int         s_task_fail_at_call  = 0;
static int         s_critical_nesting   = 0;
static int         s_irq_disabled       = 0;
static uint32_t    s_notify_count       = 0U;
static uint32_t    s_last_notify_bits   = 0U;

void StubFreeRTOS_Reset( void )
{
    s_eg_idx            = 0;
    s_eg_bits[0]        = 0U;
    s_eg_bits[1]        = 0U;
    s_fail_next_take    = 0;
    s_lock_balance      = 0U;
    s_mock_tick         = 0U;
    s_task_create_cnt   = 0;
    s_task_fail_at_call = 0;
    s_critical_nesting  = 0;
    s_irq_disabled      = 0;
    s_notify_count      = 0U;
    s_last_notify_bits  = 0U;
}

void StubFreeRTOS_SetTick( TickType_t tick ) { s_mock_tick = tick; }
void StubFreeRTOS_SetTaskCreateFailAt( int call_index ) { s_task_fail_at_call = call_index; s_task_create_cnt = 0; }
int  StubFreeRTOS_InCriticalSection( void ) { return ( s_critical_nesting > 0 ) ? 1 : 0; }
int  StubFreeRTOS_AreInterruptsDisabled( void ) { return s_irq_disabled; }
void StubFreeRTOS_OnDisableInterrupts( void ) { s_irq_disabled = 1; }
void StubFreeRTOS_OnEnterCritical( void ) { s_critical_nesting++; }
void StubFreeRTOS_OnExitCritical( void ) { if( s_critical_nesting > 0 ) { s_critical_nesting--; } }

void StubFreeRTOS_SetMutexFailNext( int fail )
{
    s_fail_next_take = fail;
}

uint32_t StubFreeRTOS_GetMutexLockBalance( void )
{
    return s_lock_balance;
}

SemaphoreHandle_t xSemaphoreCreateMutex( void )
{
    return ( SemaphoreHandle_t ) &s_dummy_mutex;
}

BaseType_t xSemaphoreTake( SemaphoreHandle_t xSemaphore, TickType_t xBlockTime )
{
    (void)xBlockTime;
    if( ( xSemaphore == NULL ) || ( s_fail_next_take != 0 ) )
    {
        s_fail_next_take = 0;
        return pdFALSE;
    }
    s_lock_balance++;
    return pdTRUE;
}

BaseType_t xSemaphoreGive( SemaphoreHandle_t xSemaphore )
{
    if( ( xSemaphore == NULL ) || ( s_lock_balance == 0U ) )
    {
        return pdFALSE;
    }
    s_lock_balance--;
    return pdTRUE;
}

EventGroupHandle_t xEventGroupCreate( void )
{
    int idx = ( s_eg_idx < 2 ) ? s_eg_idx++ : 1;
    s_eg_bits[idx] = 0U;
    return ( EventGroupHandle_t ) &s_dummy_eg[idx];
}

EventBits_t xEventGroupSetBits( EventGroupHandle_t xEventGroup, const EventBits_t uxBitsToSet )
{
    int idx = ( xEventGroup == ( EventGroupHandle_t ) &s_dummy_eg[0] ) ? 0 : 1;
    s_eg_bits[idx] |= uxBitsToSet;
    return s_eg_bits[idx];
}

EventBits_t xEventGroupGetBits( EventGroupHandle_t xEventGroup )
{
    int idx = ( xEventGroup == ( EventGroupHandle_t ) &s_dummy_eg[0] ) ? 0 : 1;
    return s_eg_bits[idx];
}

EventBits_t xEventGroupClearBits( EventGroupHandle_t xEventGroup, const EventBits_t uxBitsToClear )
{
    int idx = ( xEventGroup == ( EventGroupHandle_t ) &s_dummy_eg[0] ) ? 0 : 1;
    EventBits_t prev = s_eg_bits[idx];
    s_eg_bits[idx] &= ~uxBitsToClear;
    return prev;
}

EventBits_t xEventGroupWaitBits( EventGroupHandle_t xEventGroup,
                                 const EventBits_t uxBitsToWaitFor,
                                 const BaseType_t xClearOnExit,
                                 const BaseType_t xWaitForAllBits,
                                 TickType_t xTicksToWait )
{
    int idx = ( xEventGroup == ( EventGroupHandle_t ) &s_dummy_eg[0] ) ? 0 : 1;
    EventBits_t prev = s_eg_bits[idx] & uxBitsToWaitFor;
    (void)xWaitForAllBits;
    (void)xTicksToWait;
    if( xClearOnExit != pdFALSE )
    {
        s_eg_bits[idx] &= ~uxBitsToWaitFor;
    }
    return prev;
}

QueueHandle_t xQueueCreate( UBaseType_t uxQueueLength, UBaseType_t uxItemSize )
{
    (void)uxQueueLength;
    (void)uxItemSize;
    return ( QueueHandle_t ) &s_dummy_queue;
}

BaseType_t xQueueSendFromISR( QueueHandle_t xQueue,
                              const void * const pvItemToQueue,
                              BaseType_t * const pxHigherPriorityTaskWoken )
{
    (void)xQueue;
    (void)pvItemToQueue;
    if( pxHigherPriorityTaskWoken != NULL ) { *pxHigherPriorityTaskWoken = pdFALSE; }
    return pdPASS;
}

BaseType_t xQueueReceive( QueueHandle_t xQueue,
                          void * const pvBuffer,
                          TickType_t xTicksToWait )
{
    (void)xQueue;
    (void)pvBuffer;
    (void)xTicksToWait;
    return pdFALSE;
}

BaseType_t xTaskCreate( TaskFunction_t pxTaskCode,
                        const char * const pcName,
                        const uint16_t usStackDepth,
                        void * const pvParameters,
                        UBaseType_t uxPriority,
                        TaskHandle_t * const pxCreatedTask )
{
    static int s_dummy_task;
    (void)pxTaskCode; (void)pcName; (void)usStackDepth; (void)pvParameters; (void)uxPriority;
    s_task_create_cnt++;
    if( ( s_task_fail_at_call > 0 ) && ( s_task_create_cnt == s_task_fail_at_call ) )
    {
        return errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY;
    }
    if( pxCreatedTask != NULL ) { *pxCreatedTask = ( TaskHandle_t ) &s_dummy_task; }
    return pdPASS;
}

void vTaskStartScheduler( void ) {}

TickType_t xTaskGetTickCount( void ) { return s_mock_tick; }
TickType_t xTaskGetTickCountFromISR( void ) { return s_mock_tick; }
void vTaskDelay( const TickType_t xTicksToDelay ) { s_mock_tick += xTicksToDelay; }
void vTaskDelayUntil( TickType_t * const pxPreviousWakeTime, const TickType_t xTimeIncrement )
{
    *pxPreviousWakeTime += xTimeIncrement;
    s_mock_tick = *pxPreviousWakeTime;
}
BaseType_t xTaskNotify( TaskHandle_t t, uint32_t v, eNotifyAction a )
{
    (void)t;
    (void)a;
    s_last_notify_bits = v;
    if( ( a == eSetBits ) || ( v != 0U ) )
    {
        s_notify_count++;
    }
    return pdPASS;
}
uint32_t StubFreeRTOS_GetNotifyCount( uint32_t bits_mask )
{
    if( bits_mask == 0U )
    {
        return s_notify_count;
    }
    return ( ( s_last_notify_bits & bits_mask ) != 0U ) ? s_notify_count : 0U;
}
BaseType_t xTaskNotifyWait( uint32_t ce, uint32_t cx, uint32_t *pv, TickType_t w )
{ (void)ce; (void)cx; if(pv) *pv = 0U; (void)w; return pdFALSE; }
uint32_t ulTaskNotifyTake( BaseType_t c, TickType_t w )
{ (void)c; (void)w; return 0U; }
void vTaskNotifyGiveFromISR( TaskHandle_t t, BaseType_t *w )
{ (void)t; if(w) *w = pdFALSE; }
