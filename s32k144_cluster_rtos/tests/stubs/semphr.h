#ifndef STUB_SEMPHR_H
#define STUB_SEMPHR_H

#include "FreeRTOS.h"

typedef void * SemaphoreHandle_t;

SemaphoreHandle_t xSemaphoreCreateMutex( void );
BaseType_t xSemaphoreTake( SemaphoreHandle_t xSemaphore, TickType_t xBlockTime );
BaseType_t xSemaphoreGive( SemaphoreHandle_t xSemaphore );

/* Test control helper */
void StubFreeRTOS_Reset( void );
void StubFreeRTOS_SetMutexFailNext( int fail );
uint32_t StubFreeRTOS_GetMutexLockBalance( void );
void StubFreeRTOS_SetTick( TickType_t tick );
void StubFreeRTOS_SetTaskCreateFailAt( int call_index );
int  StubFreeRTOS_InCriticalSection( void );
int  StubFreeRTOS_AreInterruptsDisabled( void );

#endif
