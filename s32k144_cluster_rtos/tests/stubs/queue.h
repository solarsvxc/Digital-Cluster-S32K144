#ifndef STUB_QUEUE_H
#define STUB_QUEUE_H

#include "FreeRTOS.h"

typedef void * QueueHandle_t;

QueueHandle_t xQueueCreate( UBaseType_t uxQueueLength, UBaseType_t uxItemSize );
BaseType_t xQueueSendFromISR( QueueHandle_t xQueue,
                              const void * const pvItemToQueue,
                              BaseType_t * const pxHigherPriorityTaskWoken );
BaseType_t xQueueReceive( QueueHandle_t xQueue,
                          void * const pvBuffer,
                          TickType_t xTicksToWait );

#endif
