#include "can_protocol.h"
#include <string.h>

static uint8_t encode_tpms_wheel_status( uint8_t p_x2 )
{
    if( ( p_x2 < P1_TPMS_CRIT_LOW_X2 ) || ( p_x2 > P1_TPMS_CRIT_HIGH_X2 ) )
    {
        return 2U; /* Critical */
    }
    if( ( p_x2 < P1_TPMS_WARN_LOW_X2 ) || ( p_x2 > P1_TPMS_WARN_HIGH_X2 ) )
    {
        return 1U; /* Warning */
    }
    return 0U; /* Normal */
}

void CanProtocol_EncodePowertrain( const VehicleState_t *snap,
                                   uint8_t               alive_counter,
                                   uint8_t               out_data[8] )
{
    int16_t coolant_encoded;
    uint8_t gear_bits;

    if( ( snap == NULL ) || ( out_data == NULL ) )
    {
        return;
    }

    memset( out_data, 0, 8U );

    /* Byte 0..1: speed_x10 (uint16 LE) */
    out_data[0] = ( uint8_t ) ( snap->speed_x10 & 0xFFU );
    out_data[1] = ( uint8_t ) ( ( snap->speed_x10 >> 8U ) & 0xFFU );

    /* Byte 2..3: rpm (uint16 LE) */
    out_data[2] = ( uint8_t ) ( snap->rpm & 0xFFU );
    out_data[3] = ( uint8_t ) ( ( snap->rpm >> 8U ) & 0xFFU );

    /* Byte 4: coolant_temp_c + 40 offset */
    coolant_encoded = ( int16_t ) ( snap->coolant_temp_c + 40 );
    if( coolant_encoded < 0 )
    {
        coolant_encoded = 0;
    }
    else if( coolant_encoded > 255 )
    {
        coolant_encoded = 255;
    }
    out_data[4] = ( uint8_t ) coolant_encoded;

    /* Byte 5: fuel_pct (0..100) */
    out_data[5] = ( snap->fuel_pct > 100U ) ? 100U : snap->fuel_pct;

    /* Byte 6: battery_x10 (0.1 V) */
    out_data[6] = snap->battery_x10;

    /* Byte 7: bits [1:0] = gear, bits [7:4] = alive_counter */
    gear_bits   = ( uint8_t ) ( ( ( uint8_t ) snap->gear ) & 0x03U );
    out_data[7] = ( uint8_t ) ( gear_bits | ( ( alive_counter & 0x0FU ) << 4U ) );
}

void CanProtocol_EncodeTelltales( const VehicleState_t *snap,
                                  uint8_t               out_data[8] )
{
    uint8_t flags = 0U;

    if( ( snap == NULL ) || ( out_data == NULL ) )
    {
        return;
    }

    memset( out_data, 0, 8U );

    if( snap->turn_left )       flags |= ( uint8_t ) ( 1U << 0U );
    if( snap->turn_right )      flags |= ( uint8_t ) ( 1U << 1U );
    if( snap->hazard_light )    flags |= ( uint8_t ) ( 1U << 2U );
    if( snap->parking_brake )   flags |= ( uint8_t ) ( 1U << 3U );
    if( snap->seat_belt_alert ) flags |= ( uint8_t ) ( 1U << 4U );
    if( snap->door_alert )      flags |= ( uint8_t ) ( 1U << 5U );

    out_data[0] = flags;
    out_data[1] = ( uint8_t ) ( snap->doors_mask & 0x0FU );
    out_data[2] = ( uint8_t ) ( snap->alert_mask & P1_ALL_MASK );
    out_data[3] = ( uint8_t ) ( snap->ack_mask & P1_ALL_MASK );
}

void CanProtocol_EncodeTpms( const VehicleState_t *snap,
                             uint8_t               out_data[8] )
{
    uint8_t st_fl;
    uint8_t st_fr;
    uint8_t st_rl;
    uint8_t st_rr;

    if( ( snap == NULL ) || ( out_data == NULL ) )
    {
        return;
    }

    memset( out_data, 0, 8U );

    out_data[0] = snap->tpms_fl_x2;
    out_data[1] = snap->tpms_fr_x2;
    out_data[2] = snap->tpms_rl_x2;
    out_data[3] = snap->tpms_rr_x2;

    st_fl = encode_tpms_wheel_status( snap->tpms_fl_x2 );
    st_fr = encode_tpms_wheel_status( snap->tpms_fr_x2 );
    st_rl = encode_tpms_wheel_status( snap->tpms_rl_x2 );
    st_rr = encode_tpms_wheel_status( snap->tpms_rr_x2 );

    out_data[4] = ( uint8_t ) ( ( st_fl & 0x03U ) |
                                ( ( st_fr & 0x03U ) << 2U ) |
                                ( ( st_rl & 0x03U ) << 4U ) |
                                ( ( st_rr & 0x03U ) << 6U ) );
}

bool CanProtocol_DecodeCommand( uint32_t       can_id,
                                const uint8_t *data,
                                uint8_t        dlc,
                                CanCommand_t  *out_cmd )
{
    uint16_t raw_rate;
    uint8_t  field_id;

    if( ( data == NULL ) || ( out_cmd == NULL ) || ( can_id != CAN_ID_HMI_CMD ) || ( dlc < 1U ) )
    {
        return false;
    }

    memset( out_cmd, 0, sizeof( *out_cmd ) );

    switch( data[0] )
    {
        case ( uint8_t ) CAN_CMD_ACK_ALERT:
            if( dlc < 2U )
            {
                return false;
            }
            out_cmd->type     = CAN_CMD_ACK_ALERT;
            out_cmd->ack_mask = ( uint8_t ) ( data[1] & P1_ALL_MASK );
            return true;

        case ( uint8_t ) CAN_CMD_SET_RATE:
            if( dlc < 3U )
            {
                return false;
            }
            raw_rate = ( uint16_t ) data[1] | ( ( uint16_t ) data[2] << 8U );
            if( raw_rate < CAN_TX_PERIOD_MIN_MS )
            {
                raw_rate = CAN_TX_PERIOD_MIN_MS;
            }
            else if( raw_rate > CAN_TX_PERIOD_MAX_MS )
            {
                raw_rate = CAN_TX_PERIOD_MAX_MS;
            }
            out_cmd->type    = CAN_CMD_SET_RATE;
            out_cmd->rate_ms = raw_rate;
            return true;

        case ( uint8_t ) CAN_CMD_SET_SIM:
            if( dlc < 2U )
            {
                return false;
            }
            field_id = data[1];
            if( field_id == ( uint8_t ) SIM_FIELD_CLEAR_ALL )
            {
                out_cmd->type         = CAN_CMD_SET_SIM;
                out_cmd->sim_field_id = field_id;
                out_cmd->sim_value    = 0U;
                return true;
            }
            if( ( dlc < 4U ) || ( field_id > ( uint8_t ) SIM_FIELD_FUEL_PCT ) )
            {
                return false;
            }
            out_cmd->type         = CAN_CMD_SET_SIM;
            out_cmd->sim_field_id = field_id;
            out_cmd->sim_value    = ( uint16_t ) data[2] | ( ( uint16_t ) data[3] << 8U );
            return true;

        case ( uint8_t ) CAN_CMD_PING:
            out_cmd->type = CAN_CMD_PING;
            return true;

        default:
            return false;
    }
}
