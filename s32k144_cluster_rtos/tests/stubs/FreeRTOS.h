#ifndef STUB_FREERTOS_H
#define STUB_FREERTOS_H

#include <stdint.h>
#include <stddef.h>

typedef uint32_t TickType_t;
typedef int32_t  BaseType_t;
typedef uint32_t UBaseType_t;
typedef uint32_t EventBits_t;

#define pdTRUE                      ( ( BaseType_t ) 1 )
#define pdFALSE                     ( ( BaseType_t ) 0 )
#define pdPASS                      ( pdTRUE )
#define pdFAIL                      ( pdFALSE )
#define portMAX_DELAY               ( ( TickType_t ) 0xFFFFFFFFUL )
#define pdMS_TO_TICKS( xTimeInMs )  ( ( TickType_t ) ( xTimeInMs ) )
#define errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY ( ( BaseType_t ) -1 )
#define portYIELD_FROM_ISR( x )     do { (void)(x); } while( 0 )
#define portDISABLE_INTERRUPTS()    StubFreeRTOS_OnDisableInterrupts()
#define taskENTER_CRITICAL()        StubFreeRTOS_OnEnterCritical()
#define taskEXIT_CRITICAL()         StubFreeRTOS_OnExitCritical()

void StubFreeRTOS_OnDisableInterrupts( void );
void StubFreeRTOS_OnEnterCritical( void );
void StubFreeRTOS_OnExitCritical( void );

#include "FreeRTOSConfig.h"

#endif
