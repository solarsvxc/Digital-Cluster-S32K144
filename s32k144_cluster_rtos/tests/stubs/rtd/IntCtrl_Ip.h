#ifndef STUB_INTCTRL_IP_H
#define STUB_INTCTRL_IP_H

#include "StandardTypes.h"

typedef struct { uint32 configId; } IntCtrl_Ip_CtrlConfigType;
typedef enum { INTCTRL_IP_STATUS_SUCCESS = 0 } IntCtrl_Ip_StatusType;

extern const IntCtrl_Ip_CtrlConfigType IntCtrlConfig_0;

IntCtrl_Ip_StatusType IntCtrl_Ip_Init( const IntCtrl_Ip_CtrlConfigType *pIntCtrlCtrlConfig );

#endif
