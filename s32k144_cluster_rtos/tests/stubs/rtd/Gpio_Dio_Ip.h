#ifndef STUB_GPIO_DIO_IP_H
#define STUB_GPIO_DIO_IP_H

#include "StandardTypes.h"

typedef struct
{
    volatile uint32 PDOR;
    volatile uint32 PSOR;
    volatile uint32 PCOR;
    volatile uint32 PTOR;
    volatile uint32 PDIR;
    volatile uint32 PDDR;
    volatile uint32 PIDR;
} GPIO_Type;

typedef uint32 Gpio_Dio_Ip_PinsChannelType;
typedef uint8  Gpio_Dio_Ip_PinsLevelType;

extern GPIO_Type g_stub_gpio_ports[5];

#define IP_PTA ( &g_stub_gpio_ports[0] )
#define IP_PTB ( &g_stub_gpio_ports[1] )
#define IP_PTC ( &g_stub_gpio_ports[2] )
#define IP_PTD ( &g_stub_gpio_ports[3] )
#define IP_PTE ( &g_stub_gpio_ports[4] )

void Gpio_Dio_Ip_WritePin( GPIO_Type * const base,
                           Gpio_Dio_Ip_PinsChannelType pin,
                           Gpio_Dio_Ip_PinsLevelType value );

Gpio_Dio_Ip_PinsLevelType Gpio_Dio_Ip_ReadPin( const GPIO_Type * const base,
                                               Gpio_Dio_Ip_PinsChannelType pin );

#endif
