#include "Gpio_Dio_Ip.h"
#include "Port_Ci_Port_Ip.h"
#include "Clock_Ip.h"
#include "IntCtrl_Ip.h"
#include "Adc_Ip.h"
#include "FlexCAN_Ip.h"
#include "Wdog_Ip.h"
#include "OsIf.h"
#include <stddef.h>
#include <string.h>

#ifdef UNIT_TEST
#include "semphr.h"
#include "vehicle_state.h"
#include "tasks/app_tasks.h"
#endif

GPIO_Type g_stub_gpio_ports[5];
const Port_Ci_Port_Ip_PinSettingsConfig g_pin_mux_InitConfigArr0[NUM_OF_CONFIGURED_PINS0] = { {0U} };
const Clock_Ip_ClockConfigType Clock_Ip_aClockConfig[1] = { {0U} };
const IntCtrl_Ip_CtrlConfigType IntCtrlConfig_0 = { 0U };
const Adc_Ip_ConfigType AdcHwUnit_0 = { 0U, NULL };
Flexcan_Ip_StateType FlexCAN_State0 = { 0U };
const Flexcan_Ip_ConfigType FlexCAN_Config0 = { 0U };
const Wdog_Ip_ConfigType Wdog_Ip_Cfg0 = { 1000U };

static Flexcan_Ip_StatusType s_mb_status[16];
static uint32                s_mb_send_cnt[16];
static uint32                s_unprotected_ptd_writes = 0U;
static bool                  s_ipc_ready_before_irq   = false;
static bool                  s_osif_initialized       = false;
static bool                  s_osif_ready_before_adc  = false;

void StubRtd_Reset( void )
{
    memset( g_stub_gpio_ports, 0, sizeof( g_stub_gpio_ports ) );
    memset( s_mb_status, 0, sizeof( s_mb_status ) );
    memset( s_mb_send_cnt, 0, sizeof( s_mb_send_cnt ) );
    s_unprotected_ptd_writes = 0U;
    s_ipc_ready_before_irq   = false;
    s_osif_initialized       = false;
    s_osif_ready_before_adc  = false;
}

void StubRtd_SetMbStatus( uint8 mb_idx, Flexcan_Ip_StatusType st )
{
    if( mb_idx < 16U ) { s_mb_status[mb_idx] = st; }
}

uint32 StubRtd_GetCanSendCount( uint8 mb_idx )
{
    return ( mb_idx < 16U ) ? s_mb_send_cnt[mb_idx] : 0U;
}

uint32 StubRtd_GetUnprotectedPtdWrites( void )
{
    return s_unprotected_ptd_writes;
}

bool StubRtd_WasIpcReadyBeforeIrqInit( void )
{
    return s_ipc_ready_before_irq;
}

bool StubRtd_WasOsIfReadyBeforeAdc( void )
{
    return s_osif_ready_before_adc;
}

void OsIf_Init( const void * Config )
{
    (void)Config;
    s_osif_initialized = true;
}

void Gpio_Dio_Ip_WritePin( GPIO_Type * const base,
                           Gpio_Dio_Ip_PinsChannelType pin,
                           Gpio_Dio_Ip_PinsLevelType value )
{
#ifdef UNIT_TEST
    if( ( base == IP_PTD ) &&
        ( StubFreeRTOS_InCriticalSection() == 0 ) &&
        ( StubFreeRTOS_AreInterruptsDisabled() == 0 ) )
    {
        s_unprotected_ptd_writes++;
    }
#endif
    if( base != NULL )
    {
        if( value != 0U ) { base->PDOR |= ( 1UL << pin ); }
        else              { base->PDOR &= ~( 1UL << pin ); }
    }
}

Gpio_Dio_Ip_PinsLevelType Gpio_Dio_Ip_ReadPin( const GPIO_Type * const base,
                                               Gpio_Dio_Ip_PinsChannelType pin )
{
    if( base == NULL ) { return 0U; }
    return ( ( base->PDIR >> pin ) & 1UL ) ? 1U : 0U;
}

Port_Ci_Port_Ip_PortStatusType Port_Ci_Port_Ip_Init( uint32 pinCount,
                                                     const Port_Ci_Port_Ip_PinSettingsConfig config[] )
{
    (void)pinCount; (void)config;
    return PORT_CI_PORT_SUCCESS;
}

Clock_Ip_StatusType Clock_Ip_Init( const Clock_Ip_ClockConfigType * Config )
{
    (void)Config;
    return CLOCK_IP_SUCCESS;
}

IntCtrl_Ip_StatusType IntCtrl_Ip_Init( const IntCtrl_Ip_CtrlConfigType *pIntCtrlCtrlConfig )
{
    (void)pIntCtrlCtrlConfig;
#ifdef UNIT_TEST
    s_ipc_ready_before_irq = ( g_canRxQueue != NULL ) &&
                             ( g_analogTaskHandle != NULL ) &&
                             ( g_canTxTaskHandle != NULL ) &&
                             ( StubFreeRTOS_AreInterruptsDisabled() != 0 );
#endif
    return INTCTRL_IP_STATUS_SUCCESS;
}

void Adc_Ip_Init( const uint32 Instance, const Adc_Ip_ConfigType * const Config )
{
    (void)Instance; (void)Config;
    s_osif_ready_before_adc = s_osif_initialized;
}

Adc_Ip_StatusType Adc_Ip_DoCalibration( const uint32 Instance )
{
    (void)Instance;
    return ADC_IP_STATUS_SUCCESS;
}

void Adc_Ip_StartConversion( const uint32 Instance,
                             Adc_Ip_InputChannelType InputChannel,
                             const boolean IntEnable )
{
    (void)Instance; (void)InputChannel; (void)IntEnable;
}

uint16 Adc_Ip_GetConvData( const uint32 Instance, const uint8 ControlChanIdx )
{
    (void)Instance; (void)ControlChanIdx;
    return 0U;
}

Flexcan_Ip_StatusType FlexCAN_Ip_Init( uint8 i, Flexcan_Ip_StateType *s, const Flexcan_Ip_ConfigType *c )
{
    (void)i; (void)s; (void)c;
    return FLEXCAN_STATUS_SUCCESS;
}

Flexcan_Ip_StatusType FlexCAN_Ip_ConfigRxMb( uint8 i, uint8 m, const Flexcan_Ip_DataInfoType *r, uint32 id )
{
    (void)i; (void)m; (void)r; (void)id;
    return FLEXCAN_STATUS_SUCCESS;
}

Flexcan_Ip_StatusType FlexCAN_Ip_SetStartMode( uint8 i )
{
    (void)i;
    return FLEXCAN_STATUS_SUCCESS;
}

Flexcan_Ip_StatusType FlexCAN_Ip_Receive( uint8 i, uint8 m, Flexcan_Ip_MsgBuffType *d, boolean p )
{
    (void)i; (void)m; (void)d; (void)p;
    return FLEXCAN_STATUS_SUCCESS;
}

Flexcan_Ip_StatusType FlexCAN_Ip_Send( uint8 i, uint8 m, const Flexcan_Ip_DataInfoType *t, uint32 id, const uint8 *d )
{
    (void)i; (void)t; (void)id; (void)d;
    if( m < 16U ) { s_mb_send_cnt[m]++; }
    return FLEXCAN_STATUS_SUCCESS;
}

Flexcan_Ip_StatusType FlexCAN_Ip_GetTransferStatus( uint8 i, uint8 m )
{
    (void)i;
    return ( m < 16U ) ? s_mb_status[m] : FLEXCAN_STATUS_SUCCESS;
}

Flexcan_Ip_StatusType FlexCAN_Ip_AbortTransfer( uint8 i, uint8 m )
{
    (void)i;
    if( m < 16U ) { s_mb_status[m] = FLEXCAN_STATUS_SUCCESS; }
    return FLEXCAN_STATUS_SUCCESS;
}

Wdog_Ip_StatusType Wdog_Ip_Init( const uint8 Instance, const Wdog_Ip_ConfigType * const ConfigPtr )
{
    (void)Instance; (void)ConfigPtr;
    return WDOG_IP_STATUS_SUCCESS;
}

void Wdog_Ip_Service( const uint8 Instance )
{
    (void)Instance;
}
