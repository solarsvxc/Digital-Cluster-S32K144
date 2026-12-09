#include "tasks/app_tasks.h"
#include "Gpio_Dio_Ip.h"
#include <string.h>

void Digital_StepDebounce( DigitalDebounceState_t *st,
                           uint8_t                 raw_active_mask,
                           DigitalStepEvents_t    *out_events )
{
    uint8_t ch;

    if( out_events != NULL )
    {
        out_events->gear_or_switch_changed = false;
        out_events->ack_btn_pressed        = false;
    }
    if( st == NULL )
    {
        return;
    }

    if( !st->initialized )
    {
        st->stable_mask = raw_active_mask;
        memset( st->cnt, 0, sizeof( st->cnt ) );
        st->gear        = GEAR_POS_P;
        st->initialized = true;
        return;
    }

    for( ch = 0U; ch < 8U; ch++ )
    {
        uint8_t bit_mask   = ( uint8_t ) ( 1U << ch );
        uint8_t raw_bit    = ( ( raw_active_mask & bit_mask ) != 0U ) ? 1U : 0U;
        uint8_t stable_bit = ( ( st->stable_mask & bit_mask ) != 0U ) ? 1U : 0U;

        if( raw_bit != stable_bit )
        {
            st->cnt[ch]++;
            if( st->cnt[ch] >= DIGITAL_DEBOUNCE_SAMPLES )
            {
                st->stable_mask ^= bit_mask;
                st->cnt[ch]      = 0U;

                if( ch == DIG_CH_BTN_GEAR )
                {
                    if( raw_bit == 1U )
                    {
                        /* Rising edge on SW2 cycles P -> R -> N -> D -> P */
                        st->gear = ( GearPosition_t ) ( ( ( uint8_t ) st->gear + 1U ) & 0x03U );
                        if( out_events != NULL )
                        {
                            out_events->gear_or_switch_changed = true;
                        }
                    }
                }
                else if( ch == DIG_CH_BTN_ACK )
                {
                    if( ( raw_bit == 1U ) && ( out_events != NULL ) )
                    {
                        out_events->ack_btn_pressed = true;
                    }
                }
                else
                {
                    if( out_events != NULL )
                    {
                        out_events->gear_or_switch_changed = true;
                    }
                }
            }
        }
        else
        {
            st->cnt[ch] = 0U;
        }
    }
}

static uint8_t read_raw_digital_inputs( void )
{
    uint8_t mask = 0U;

    /* EVB pushbuttons: external pull-down -> Active-High (1 = pressed) */
    if( Gpio_Dio_Ip_ReadPin( IP_PTC, BTN_GEAR_NEXT_PIN ) == BTN_EVB_ACTIVE_LEVEL )
    {
        mask |= ( 1U << DIG_CH_BTN_GEAR );
    }
    if( Gpio_Dio_Ip_ReadPin( IP_PTC, BTN_ALERT_ACK_PIN ) == BTN_EVB_ACTIVE_LEVEL )
    {
        mask |= ( 1U << DIG_CH_BTN_ACK );
    }

    /* External switches on J1: internal pull-up -> Active-Low (0 = ON) */
    if( Gpio_Dio_Ip_ReadPin( IP_PTB, SW_TURN_LEFT_PIN ) == SW_EXT_ACTIVE_LEVEL )
    {
        mask |= ( 1U << DIG_CH_TURN_LEFT );
    }
    if( Gpio_Dio_Ip_ReadPin( IP_PTB, SW_TURN_RIGHT_PIN ) == SW_EXT_ACTIVE_LEVEL )
    {
        mask |= ( 1U << DIG_CH_TURN_RIGHT );
    }
    if( Gpio_Dio_Ip_ReadPin( IP_PTB, SW_HAZARD_PIN ) == SW_EXT_ACTIVE_LEVEL )
    {
        mask |= ( 1U << DIG_CH_HAZARD );
    }
    if( Gpio_Dio_Ip_ReadPin( IP_PTB, SW_PARKING_BRAKE_PIN ) == SW_EXT_ACTIVE_LEVEL )
    {
        mask |= ( 1U << DIG_CH_EPB );
    }
    if( Gpio_Dio_Ip_ReadPin( IP_PTD, SW_SEATBELT_PIN ) == SW_EXT_ACTIVE_LEVEL )
    {
        mask |= ( 1U << DIG_CH_SEATBELT );
    }
    if( Gpio_Dio_Ip_ReadPin( IP_PTD, SW_DOOR_OPEN_PIN ) == SW_EXT_ACTIVE_LEVEL )
    {
        mask |= ( 1U << DIG_CH_DOOR );
    }

    return mask;
}

static void push_digital_to_vehicle_state( const DigitalDebounceState_t *st )
{
    uint8_t m = st->stable_mask;

    (void)VehicleState_UpdateDigital(
        st->gear,
        ( ( m & ( 1U << DIG_CH_TURN_LEFT ) )  != 0U ),
        ( ( m & ( 1U << DIG_CH_TURN_RIGHT ) ) != 0U ),
        ( ( m & ( 1U << DIG_CH_HAZARD ) )     != 0U ),
        ( ( m & ( 1U << DIG_CH_EPB ) )        != 0U ),
        ( ( m & ( 1U << DIG_CH_SEATBELT ) )   != 0U ),
        ( ( m & ( 1U << DIG_CH_DOOR ) )       != 0U )
    );
}

void DigitalInTask( void *pvParameters )
{
    DigitalDebounceState_t debounce;
    DigitalStepEvents_t    events;
    TickType_t             last_wake_tick;
    bool                   first_sync = true;

    (void)pvParameters;
    memset( &debounce, 0, sizeof( debounce ) );
    last_wake_tick = xTaskGetTickCount();

    for( ;; )
    {
        uint8_t raw_mask = read_raw_digital_inputs();
        Digital_StepDebounce( &debounce, raw_mask, &events );

        if( first_sync || events.gear_or_switch_changed )
        {
            push_digital_to_vehicle_state( &debounce );
            first_sync = false;
        }

        if( events.ack_btn_pressed && ( g_alertEvents != NULL ) )
        {
            (void)xEventGroupSetBits( g_alertEvents, EVT_ACK_BTN );
        }

        if( events.gear_or_switch_changed )
        {
            if( g_canTxTaskHandle != NULL )
            {
                (void)xTaskNotify( g_canTxTaskHandle, NOTIFY_TX_IMMEDIATE_0X101, eSetBits );
            }
            if( g_alertEvents != NULL )
            {
                (void)xEventGroupSetBits( g_alertEvents, EVT_ALERT_EVALUATE );
            }
        }

        if( g_wdogEvents != NULL )
        {
            (void)xEventGroupSetBits( g_wdogEvents, WDOG_BIT_DIGITAL_IN );
        }

        vTaskDelayUntil( &last_wake_tick, pdMS_TO_TICKS( DIGITAL_SCAN_PERIOD_MS ) );
    }
}
