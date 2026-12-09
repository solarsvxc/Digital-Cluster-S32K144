#ifndef STUB_WDOG_IP_H
#define STUB_WDOG_IP_H

#include "StandardTypes.h"

typedef enum
{
    WDOG_IP_STATUS_SUCCESS = 0U,
    WDOG_IP_STATUS_ERROR   = 1U
} Wdog_Ip_StatusType;

typedef struct { uint32 timeoutValue; } Wdog_Ip_ConfigType;

extern const Wdog_Ip_ConfigType Wdog_Ip_Cfg0;

Wdog_Ip_StatusType Wdog_Ip_Init( const uint8 Instance,
                                 const Wdog_Ip_ConfigType * const ConfigPtr );
void Wdog_Ip_Service( const uint8 Instance );

#endif
