#ifndef STUB_ADC_IP_H
#define STUB_ADC_IP_H

#include "StandardTypes.h"

typedef enum
{
    ADC_IP_INPUTCHAN_EXT0  = 0U,
    ADC_IP_INPUTCHAN_EXT2  = 2U,
    ADC_IP_INPUTCHAN_EXT4  = 4U,
    ADC_IP_INPUTCHAN_EXT5  = 5U,
    ADC_IP_INPUTCHAN_EXT12 = 12U
} Adc_Ip_InputChannelType;

typedef enum
{
    ADC_IP_STATUS_SUCCESS = 0U,
    ADC_IP_STATUS_TIMEOUT = 1U
} Adc_Ip_StatusType;

typedef struct
{
    uint32 resolution;
    void (*ConvCompleteNotification)( const uint8 ControlChanIdx );
} Adc_Ip_ConfigType;

extern const Adc_Ip_ConfigType AdcHwUnit_0;

void Adc_Ip_Init( const uint32 Instance, const Adc_Ip_ConfigType * const Config );
Adc_Ip_StatusType Adc_Ip_DoCalibration( const uint32 Instance );
void Adc_Ip_StartConversion( const uint32 Instance,
                             Adc_Ip_InputChannelType InputChannel,
                             const boolean IntEnable );
uint16 Adc_Ip_GetConvData( const uint32 Instance, const uint8 ControlChanIdx );

#endif
