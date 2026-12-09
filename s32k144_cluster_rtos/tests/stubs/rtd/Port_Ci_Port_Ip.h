#ifndef STUB_PORT_CI_PORT_IP_H
#define STUB_PORT_CI_PORT_IP_H

#include "StandardTypes.h"

typedef struct { uint32 pinPortIdx; } Port_Ci_Port_Ip_PinSettingsConfig;
typedef enum { PORT_CI_PORT_SUCCESS = 0 } Port_Ci_Port_Ip_PortStatusType;

#define NUM_OF_CONFIGURED_PINS0 ( 18U )
extern const Port_Ci_Port_Ip_PinSettingsConfig g_pin_mux_InitConfigArr0[NUM_OF_CONFIGURED_PINS0];

Port_Ci_Port_Ip_PortStatusType Port_Ci_Port_Ip_Init( uint32 pinCount,
                                                     const Port_Ci_Port_Ip_PinSettingsConfig config[] );

#endif
