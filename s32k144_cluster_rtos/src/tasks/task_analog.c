#include "tasks/app_tasks.h"
#include "Adc_Ip.h"
#include <string.h>

TaskHandle_t g_analogTaskHandle = NULL;

static const Adc_Ip_InputChannelType s_adcChannels[APP_ADC_NUM_CHANNELS] =
{
    ADC_IP_INPUTCHAN_EXT12, /* ANALOG_CH_SPEED_IDX   : PTC14 (EVB RV1) */
    ADC_IP_INPUTCHAN_EXT4,  /* ANALOG_CH_RPM_IDX     : PTB0  (J4-05)   */
    ADC_IP_INPUTCHAN_EXT5,  /* ANALOG_CH_COOLANT_IDX : PTB1  (J4-07)   */
    ADC_IP_INPUTCHAN_EXT2   /* ANALOG_CH_FUEL_IDX    : PTA6  (J4-09)   */
};

uint16_t Analog_FilterStepIirQ4( AnalogFilterState_t *st,
                                 uint8_t              ch_idx,
                                 uint16_t             raw_12bit )
{
    uint32_t clamped;

    if( ( st == NULL ) || ( ch_idx >= APP_ADC_NUM_CHANNELS ) )
    {
        return 0U;
    }

    clamped = ( raw_12bit > APP_ADC_RAW_MAX ) ? APP_ADC_RAW_MAX : raw_12bit;

    if( !st->seeded[ch_idx] )
    {
        st->filt_q4[ch_idx] = clamped << 4U;
        st->seeded[ch_idx]  = true;
        return ( uint16_t ) clamped;
    }

    /* Fixed-point Q4 IIR with alpha = 0.25: y[n] = 0.75*y[n-1] + 0.25*x[n] */
    st->filt_q4[ch_idx] = ( 3UL * st->filt_q4[ch_idx] + ( clamped << 4U ) + 2UL ) >> 2U;
    return ( uint16_t ) ( ( st->filt_q4[ch_idx] + 8UL ) >> 4U );
}

void Analog_ScaleEngineering( const uint16_t filtered_raw[APP_ADC_NUM_CHANNELS],
                              uint16_t      *out_speed_x10,
                              uint16_t      *out_rpm,
                              int16_t       *out_coolant_c,
                              uint8_t       *out_fuel_pct )
{
    uint32_t span_coolant = ( uint32_t ) ( COOLANT_TEMP_MAX_C - COOLANT_TEMP_MIN_C );

    if( ( filtered_raw == NULL ) || ( out_speed_x10 == NULL ) ||
        ( out_rpm == NULL ) || ( out_coolant_c == NULL ) || ( out_fuel_pct == NULL ) )
    {
        return;
    }

    *out_speed_x10 = ( uint16_t ) ( ( ( uint32_t ) filtered_raw[ANALOG_CH_SPEED_IDX] * SPEED_X10_MAX + 2047UL ) / APP_ADC_RAW_MAX );
    *out_rpm       = ( uint16_t ) ( ( ( uint32_t ) filtered_raw[ANALOG_CH_RPM_IDX]   * RPM_MAX       + 2047UL ) / APP_ADC_RAW_MAX );
    *out_coolant_c = ( int16_t )  ( COOLANT_TEMP_MIN_C +
                                    ( int32_t ) ( ( ( uint32_t ) filtered_raw[ANALOG_CH_COOLANT_IDX] * span_coolant + 2047UL ) / APP_ADC_RAW_MAX ) );
    *out_fuel_pct  = ( uint8_t )  ( ( ( uint32_t ) filtered_raw[ANALOG_CH_FUEL_IDX]  * FUEL_PCT_MAX  + 2047UL ) / APP_ADC_RAW_MAX );
}

/*---------------------------------------------------------------------------
 * RTD ADC0 Conversion Complete Callback (ISR Context, NVIC Priority = 6 >= 5)
 * Configured in S32CT Peripherals -> Adc_Ip -> ConvCompleteNotification
 *---------------------------------------------------------------------------*/
void Adc0_ConvCompleteNotif( const uint8 ControlChanIdx )
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if( ( ControlChanIdx == 0U ) && ( g_analogTaskHandle != NULL ) )
    {
        vTaskNotifyGiveFromISR( g_analogTaskHandle, &xHigherPriorityTaskWoken );
        portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
    }
}

void AnalogInTask( void *pvParameters )
{
    AnalogFilterState_t filter_state;
    uint16_t            filtered_raw[APP_ADC_NUM_CHANNELS] = { 0U, 0U, 2048U, 2948U };
    TickType_t          last_wake_tick;

    (void)pvParameters;
    memset( &filter_state, 0, sizeof( filter_state ) );
    last_wake_tick = xTaskGetTickCount();

    for( ;; )
    {
        uint8_t  ch;
        uint16_t speed_x10 = 0U;
        uint16_t rpm       = 0U;
        int16_t  coolant_c = 88;
        uint8_t  fuel_pct  = 72U;

        for( ch = 0U; ch < APP_ADC_NUM_CHANNELS; ch++ )
        {
            /* Clear any stale notification count before software trigger */
            (void)ulTaskNotifyTake( pdTRUE, 0U );

            Adc_Ip_StartConversion( APP_ADC_INSTANCE, s_adcChannels[ch], TRUE );

            /* Wait up to 10 ms for ADC0 ISR; on timeout keep previous IIR value */
            if( ulTaskNotifyTake( pdTRUE, pdMS_TO_TICKS( APP_ADC_CONV_TIMEOUT_MS ) ) > 0UL )
            {
                uint16_t raw = Adc_Ip_GetConvData( APP_ADC_INSTANCE, 0U );
                filtered_raw[ch] = Analog_FilterStepIirQ4( &filter_state, ch, raw );
            }
        }

        Analog_ScaleEngineering( filtered_raw, &speed_x10, &rpm, &coolant_c, &fuel_pct );
        (void)VehicleState_UpdateAnalog( speed_x10, rpm, coolant_c, fuel_pct );

        if( g_wdogEvents != NULL )
        {
            (void)xEventGroupSetBits( g_wdogEvents, WDOG_BIT_ANALOG_IN );
        }

        vTaskDelayUntil( &last_wake_tick, pdMS_TO_TICKS( ANALOG_SCAN_PERIOD_MS ) );
    }
}
