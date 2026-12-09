#ifndef STUB_CLOCK_IP_H
#define STUB_CLOCK_IP_H

#include "StandardTypes.h"

typedef struct { uint32 clkName; } Clock_Ip_ClockConfigType;
typedef enum { CLOCK_IP_SUCCESS = 0, CLOCK_IP_ERROR = 1 } Clock_Ip_StatusType;

extern const Clock_Ip_ClockConfigType Clock_Ip_aClockConfig[1];

Clock_Ip_StatusType Clock_Ip_Init( const Clock_Ip_ClockConfigType * Config );

#endif
