#include "vehicle_state.h"
#include "can_protocol.h"
#include <string.h>

static uint16_t clamp_u16( uint16_t v, uint16_t lo, uint16_t hi )
{
    if( v < lo ) return lo;
    if( v > hi ) return hi;
    return v;
}

static int16_t clamp_i16( int16_t v, int16_t lo, int16_t hi )
{
    if( v < lo ) return lo;
    if( v > hi ) return hi;
    return v;
}

void VehicleState_ResetDefaults( VehicleState_t *state )
{
    if( state == NULL )
    {
        return;
    }

    memset( state, 0, sizeof( *state ) );
    state->speed_x10      = 0U;
    state->rpm            = 0U;
    state->coolant_temp_c = DEFAULT_COOLANT_C;
    state->fuel_pct       = DEFAULT_FUEL_PCT;
    state->battery_x10    = DEFAULT_BATTERY_X10;
    state->gear           = GEAR_POS_P;
    state->tpms_fl_x2     = DEFAULT_TPMS_FRONT_X2;
    state->tpms_fr_x2     = DEFAULT_TPMS_FRONT_X2;
    state->tpms_rl_x2     = DEFAULT_TPMS_REAR_X2;
    state->tpms_rr_x2     = DEFAULT_TPMS_REAR_X2;
    state->tx_period_ms   = CAN_TX_PERIOD_DEFAULT_MS;
}

void VehicleState_UpdateAnalog( VehicleState_t *state,
                                uint16_t speed_x10,
                                uint16_t rpm,
                                int16_t  coolant_c,
                                uint8_t  fuel_pct )
{
    if( state == NULL )
    {
        return;
    }

    if( ( state->override_mask & OVR_BIT_SPEED ) == 0U )
    {
        state->speed_x10 = clamp_u16( speed_x10, 0U, SPEED_MAX_X10 );
    }
    if( ( state->override_mask & OVR_BIT_RPM ) == 0U )
    {
        state->rpm = clamp_u16( rpm, 0U, RPM_MAX );
    }
    if( ( state->override_mask & OVR_BIT_COOLANT ) == 0U )
    {
        state->coolant_temp_c = clamp_i16( coolant_c, COOLANT_MIN_C, COOLANT_MAX_C );
    }
    if( ( state->override_mask & OVR_BIT_FUEL ) == 0U )
    {
        state->fuel_pct = ( fuel_pct > FUEL_MAX_PCT ) ? FUEL_MAX_PCT : fuel_pct;
    }
}

bool VehicleState_UpdateDigital( VehicleState_t *state,
                                 GearPosition_t gear,
                                 bool turn_left,
                                 bool turn_right,
                                 bool hazard_light,
                                 bool parking_brake,
                                 bool seat_belt_alert,
                                 bool door_alert )
{
    bool changed;
    uint8_t new_doors_mask;

    if( state == NULL )
    {
        return false;
    }

    new_doors_mask = door_alert ? ( uint8_t ) DOOR_MASK_FL : 0U;

    changed = ( state->gear            != gear ) ||
              ( state->turn_left       != turn_left ) ||
              ( state->turn_right      != turn_right ) ||
              ( state->hazard_light    != hazard_light ) ||
              ( state->parking_brake   != parking_brake ) ||
              ( state->seat_belt_alert != seat_belt_alert ) ||
              ( state->door_alert      != door_alert ) ||
              ( state->doors_mask      != new_doors_mask );

    state->gear            = gear;
    state->turn_left       = turn_left;
    state->turn_right      = turn_right;
    state->hazard_light    = hazard_light;
    state->parking_brake   = parking_brake;
    state->seat_belt_alert = seat_belt_alert;
    state->door_alert      = door_alert;
    state->doors_mask      = new_doors_mask;

    return changed;
}

void VehicleState_UpdateAlerts( VehicleState_t *state, uint8_t alert_mask, uint8_t ack_mask )
{
    if( state == NULL )
    {
        return;
    }

    state->alert_mask = ( uint8_t ) ( alert_mask & P1_ALL_MASK );
    state->ack_mask   = ( uint8_t ) ( ack_mask & P1_ALL_MASK );
}

void VehicleState_LatchCanAckRequest( VehicleState_t *state, uint8_t req_mask, uint32_t rx_ms )
{
    if( state == NULL )
    {
        return;
    }

    state->pending_can_ack_req |= ( uint8_t ) ( req_mask & P1_ALL_MASK );
    state->last_rx_ms = rx_ms;
}

uint8_t VehicleState_ConsumeCanAckRequest( VehicleState_t *state )
{
    uint8_t mask;

    if( state == NULL )
    {
        return 0U;
    }

    mask = state->pending_can_ack_req;
    state->pending_can_ack_req = 0U;
    return mask;
}

void VehicleState_SetTxPeriod( VehicleState_t *state, uint16_t period_ms, uint32_t rx_ms )
{
    if( state == NULL )
    {
        return;
    }

    state->tx_period_ms = clamp_u16( period_ms, CAN_TX_PERIOD_MIN_MS, CAN_TX_PERIOD_MAX_MS );
    state->last_rx_ms   = rx_ms;
}

void VehicleState_ApplySimOverride( VehicleState_t *state, uint8_t field_id, uint16_t value, uint32_t rx_ms )
{
    if( state == NULL )
    {
        return;
    }

    state->last_rx_ms = rx_ms;

    if( field_id == ( uint8_t ) SIM_FIELD_CLEAR_ALL )
    {
        state->override_mask = 0U;
        state->battery_x10   = DEFAULT_BATTERY_X10;
        state->tpms_fl_x2    = DEFAULT_TPMS_FRONT_X2;
        state->tpms_fr_x2    = DEFAULT_TPMS_FRONT_X2;
        state->tpms_rl_x2    = DEFAULT_TPMS_REAR_X2;
        state->tpms_rr_x2    = DEFAULT_TPMS_REAR_X2;
        return;
    }

    switch( field_id )
    {
        case SIM_FIELD_BATTERY_X10:
            state->battery_x10 = ( uint8_t ) clamp_u16( value, 100U, 155U );
            state->override_mask |= OVR_BIT_BATTERY;
            break;

        case SIM_FIELD_TPMS_FL_X2:
            state->tpms_fl_x2 = ( uint8_t ) clamp_u16( value, 0U, 100U );
            state->override_mask |= OVR_BIT_TPMS_FL;
            break;

        case SIM_FIELD_TPMS_FR_X2:
            state->tpms_fr_x2 = ( uint8_t ) clamp_u16( value, 0U, 100U );
            state->override_mask |= OVR_BIT_TPMS_FR;
            break;

        case SIM_FIELD_TPMS_RL_X2:
            state->tpms_rl_x2 = ( uint8_t ) clamp_u16( value, 0U, 100U );
            state->override_mask |= OVR_BIT_TPMS_RL;
            break;

        case SIM_FIELD_TPMS_RR_X2:
            state->tpms_rr_x2 = ( uint8_t ) clamp_u16( value, 0U, 100U );
            state->override_mask |= OVR_BIT_TPMS_RR;
            break;

        case SIM_FIELD_SPEED_X10:
            state->speed_x10 = clamp_u16( value, 0U, SPEED_MAX_X10 );
            state->override_mask |= OVR_BIT_SPEED;
            break;

        case SIM_FIELD_RPM:
            state->rpm = clamp_u16( value, 0U, RPM_MAX );
            state->override_mask |= OVR_BIT_RPM;
            break;

        case SIM_FIELD_COOLANT_C:
            state->coolant_temp_c = clamp_i16( ( int16_t ) value, COOLANT_MIN_C, COOLANT_MAX_C );
            state->override_mask |= OVR_BIT_COOLANT;
            break;

        case SIM_FIELD_FUEL_PCT:
            state->fuel_pct = ( uint8_t ) clamp_u16( value, 0U, FUEL_MAX_PCT );
            state->override_mask |= OVR_BIT_FUEL;
            break;

        default:
            break;
    }
}

void VehicleState_RecordPing( VehicleState_t *state, uint32_t rx_ms )
{
    if( state == NULL )
    {
        return;
    }

    state->last_rx_ms = rx_ms;
}
