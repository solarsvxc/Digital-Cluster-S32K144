#include "can_protocol.h"
#include <string.h>

uint8_t CanProto_ClassifyTireStatus( uint8_t pressure_x2 )
{
    if( ( pressure_x2 < P1_TPMS_CRIT_LOW_X2 ) || ( pressure_x2 > P1_TPMS_CRIT_HIGH_X2 ) )
    {
        return ( uint8_t ) TPMS_STATUS_CRITICAL;
    }
    if( ( pressure_x2 < P1_TPMS_WARN_LOW_X2 ) || ( pressure_x2 > P1_TPMS_WARN_HIGH_X2 ) )
    {
        return ( uint8_t ) TPMS_STATUS_WARNING;
    }
    return ( uint8_t ) TPMS_STATUS_NORMAL;
}

void CanProto_PackPowertrain0x100( const VehicleState_t *snap,
                                   uint8_t               alive_counter,
                                   uint8_t               out_data[8] )
{
    int32_t coolant_off;

    if( ( snap == NULL ) || ( out_data == NULL ) )
    {
        return;
    }

    coolant_off = ( int32_t ) snap->coolant_temp_c + COOLANT_CAN_OFFSET;
    if( coolant_off < 0 )
    {
        coolant_off = 0;
    }
    else if( coolant_off > 255 )
    {
        coolant_off = 255;
    }

    out_data[0] = ( uint8_t ) ( snap->speed_x10 & 0xFFU );
    out_data[1] = ( uint8_t ) ( ( snap->speed_x10 >> 8U ) & 0xFFU );
    out_data[2] = ( uint8_t ) ( snap->rpm & 0xFFU );
    out_data[3] = ( uint8_t ) ( ( snap->rpm >> 8U ) & 0xFFU );
    out_data[4] = ( uint8_t ) coolant_off;
    out_data[5] = ( snap->fuel_pct > FUEL_PCT_MAX ) ? FUEL_PCT_MAX : snap->fuel_pct;
    out_data[6] = snap->battery_x10;
    out_data[7] = ( uint8_t ) ( ( ( alive_counter & 0x0FU ) << 4U ) |
                                ( ( uint8_t ) snap->gear & 0x03U ) );
}

void CanProto_PackTelltales0x101( const VehicleState_t *snap,
                                  uint8_t               out_data[8] )
{
    uint8_t flags = 0U;

    if( ( snap == NULL ) || ( out_data == NULL ) )
    {
        return;
    }

    if( snap->turn_left )       { flags |= ( 1U << 0U ); }
    if( snap->turn_right )      { flags |= ( 1U << 1U ); }
    if( snap->hazard_light )    { flags |= ( 1U << 2U ); }
    if( snap->parking_brake )   { flags |= ( 1U << 3U ); }
    if( snap->seat_belt_alert ) { flags |= ( 1U << 4U ); }
    if( snap->door_alert )      { flags |= ( 1U << 5U ); }

    out_data[0] = flags;
    out_data[1] = ( uint8_t ) ( snap->doors_mask & 0x0FU );
    out_data[2] = ( uint8_t ) ( snap->alert_mask & 0x7FU );
    out_data[3] = ( uint8_t ) ( snap->ack_mask & 0x7FU );
    out_data[4] = 0x00U;
    out_data[5] = 0x00U;
    out_data[6] = 0x00U;
    out_data[7] = 0x00U;
}

void CanProto_PackTpms0x102( const VehicleState_t *snap,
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

    st_fl = CanProto_ClassifyTireStatus( snap->tpms_fl_x2 );
    st_fr = CanProto_ClassifyTireStatus( snap->tpms_fr_x2 );
    st_rl = CanProto_ClassifyTireStatus( snap->tpms_rl_x2 );
    st_rr = CanProto_ClassifyTireStatus( snap->tpms_rr_x2 );

    out_data[0] = snap->tpms_fl_x2;
    out_data[1] = snap->tpms_fr_x2;
    out_data[2] = snap->tpms_rl_x2;
    out_data[3] = snap->tpms_rr_x2;
    out_data[4] = ( uint8_t ) ( ( st_fl << 0U ) |
                                ( st_fr << 2U ) |
                                ( st_rl << 4U ) |
                                ( st_rr << 6U ) );
    out_data[5] = 0x00U;
    out_data[6] = 0x00U;
    out_data[7] = 0x00U;
}

bool CanProto_ParseClusterCmd0x200( uint32_t         can_id,
                                    uint8_t          dlc,
                                    const uint8_t   *data,
                                    CanClusterCmd_t *out_cmd )
{
    uint16_t raw_rate;
    uint8_t  field_id;

    if( ( can_id != CAN_ID_CLUSTER_CMD ) || ( data == NULL ) || ( out_cmd == NULL ) || ( dlc < 1U ) )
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
            out_cmd->type         = CAN_CMD_ACK_ALERT;
            out_cmd->ack_req_mask = data[1];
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
