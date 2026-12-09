#include "alert_logic.h"
#include <stddef.h>

static bool is_tire_crit( uint8_t p_x2 )
{
    return ( p_x2 < P1_TPMS_CRIT_LOW_X2 ) || ( p_x2 > P1_TPMS_CRIT_HIGH_X2 );
}

uint8_t AlertLogic_EvaluateP1( const VehicleState_t *snap )
{
    uint8_t mask = 0U;
    bool    has_door;
    bool    moving_or_drive_gear;

    if( snap == NULL )
    {
        return 0U;
    }

    if( snap->coolant_temp_c >= P1_COOLANT_OVERHEAT_C )
    {
        mask |= P1_BIT_OVERHEAT;
    }

    if( snap->parking_brake && ( snap->speed_x10 > 0U ) )
    {
        mask |= P1_BIT_EPB_DRIVING;
    }

    has_door = snap->door_alert || ( snap->doors_mask != 0U );
    moving_or_drive_gear = ( snap->speed_x10 > 0U ) ||
                           ( snap->gear == GEAR_POS_R ) ||
                           ( snap->gear == GEAR_POS_D );
    if( has_door && moving_or_drive_gear )
    {
        mask |= P1_BIT_DOOR_DRIVING;
    }

    if( is_tire_crit( snap->tpms_fl_x2 ) ||
        is_tire_crit( snap->tpms_fr_x2 ) ||
        is_tire_crit( snap->tpms_rl_x2 ) ||
        is_tire_crit( snap->tpms_rr_x2 ) )
    {
        mask |= P1_BIT_TPMS_CRIT;
    }

    if( snap->fuel_pct <= P1_FUEL_CRIT_MAX_PCT )
    {
        mask |= P1_BIT_FUEL_CRIT;
    }

    if( snap->seat_belt_alert && ( snap->speed_x10 >= P1_SEATBELT_MIN_SPEED_X10 ) )
    {
        mask |= P1_BIT_SEATBELT_CRIT;
    }

    if( ( snap->battery_x10 < P1_BATTERY_CRIT_LOW_X10 ) ||
        ( snap->battery_x10 > P1_BATTERY_CRIT_HIGH_X10 ) )
    {
        mask |= P1_BIT_BATTERY_CRIT;
    }

    return ( uint8_t ) ( mask & P1_ALL_MASK );
}

void AlertLogic_Step( const VehicleState_t *snap,
                      uint8_t               prev_ack_mask,
                      uint8_t               ack_req_mask,
                      AlertEvaluation_t    *out_eval )
{
    uint8_t active;
    uint8_t acked;
    uint8_t unacked;

    if( out_eval == NULL )
    {
        return;
    }

    active  = AlertLogic_EvaluateP1( snap );
    acked   = ( uint8_t ) ( prev_ack_mask & active );
    acked  |= ( uint8_t ) ( active & ack_req_mask );
    unacked = ( uint8_t ) ( active & ( uint8_t ) ( ~acked ) );

    out_eval->active_mask  = active;
    out_eval->ack_mask     = acked;
    out_eval->unacked_mask = unacked;

    if( unacked != 0U )
    {
        out_eval->hw_mode = ALERT_HW_UNACKED_ACTIVE;
    }
    else if( active != 0U )
    {
        out_eval->hw_mode = ALERT_HW_ACKED_STEADY;
    }
    else
    {
        out_eval->hw_mode = ALERT_HW_IDLE_OFF;
    }
}

void AlertLogic_ComputePinStates( AlertHwMode_t hw_mode,
                                  uint32_t      elapsed_ms,
                                  uint8_t      *out_red_led_level,
                                  uint8_t      *out_buzzer_level )
{
    uint32_t beep_phase;
    uint32_t blink_phase;

    if( ( out_red_led_level == NULL ) || ( out_buzzer_level == NULL ) )
    {
        return;
    }

    switch( hw_mode )
    {
        case ALERT_HW_UNACKED_ACTIVE:
            /* Buzzer: 500 ms cycle (0..199 ms ON, 200..499 ms OFF) */
            beep_phase = elapsed_ms % BUZZER_BEEP_PERIOD_MS;
            *out_buzzer_level = ( beep_phase < BUZZER_BEEP_ON_MS )
                                ? BUZZER_ACTIVE_ON
                                : BUZZER_ACTIVE_OFF;

            /* Red LED: 4 Hz blink (250 ms full cycle -> 0..124 ms ON, 125..249 ms OFF) */
            blink_phase = elapsed_ms % ( LED_BLINK_4HZ_HALF_MS * 2U );
            *out_red_led_level = ( blink_phase < LED_BLINK_4HZ_HALF_MS )
                                 ? LED_ACTIVE_ON
                                 : LED_ACTIVE_OFF;
            break;

        case ALERT_HW_ACKED_STEADY:
            *out_buzzer_level  = BUZZER_ACTIVE_OFF;
            *out_red_led_level = LED_ACTIVE_ON;
            break;

        case ALERT_HW_IDLE_OFF:
        default:
            *out_buzzer_level  = BUZZER_ACTIVE_OFF;
            *out_red_led_level = LED_ACTIVE_OFF;
            break;
    }
}
