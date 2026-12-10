#ifndef CAN_PROTOCOL_H
#define CAN_PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>
#include "vehicle_state.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Command types carried in CAN ID 0x200 Byte 0 */
typedef enum
{
    CAN_CMD_NONE      = 0x00U,
    CAN_CMD_ACK_ALERT = 0x01U,
    CAN_CMD_SET_RATE  = 0x02U,
    CAN_CMD_SET_SIM   = 0x03U,
    CAN_CMD_PING      = 0x04U
} CanCmdType_t;

/* Simulation field IDs carried in CAN ID 0x200 Byte 1 when cmd == SET_SIM */
typedef enum
{
    SIM_FIELD_BATTERY_X10 = 0x00U,
    SIM_FIELD_TPMS_FL_X2  = 0x01U,
    SIM_FIELD_TPMS_FR_X2  = 0x02U,
    SIM_FIELD_TPMS_RL_X2  = 0x03U,
    SIM_FIELD_TPMS_RR_X2  = 0x04U,
    SIM_FIELD_SPEED_X10   = 0x05U,
    SIM_FIELD_RPM         = 0x06U,
    SIM_FIELD_COOLANT_C   = 0x07U,
    SIM_FIELD_FUEL_PCT    = 0x08U,
    SIM_FIELD_CLEAR_ALL   = 0xFFU
} CanSimField_t;

typedef struct
{
    CanCmdType_t type;
    uint8_t      ack_mask;
    uint16_t     rate_ms;
    uint8_t      sim_field_id;
    uint16_t     sim_value;
} CanCommand_t;

/* Encoders for TX frames (8-byte payloads) */
void CanProtocol_EncodePowertrain( const VehicleState_t *snap,
                                   uint8_t               alive_counter,
                                   uint8_t               out_data[8] );

void CanProtocol_EncodeTelltales( const VehicleState_t *snap,
                                  uint8_t               out_data[8] );

void CanProtocol_EncodeTpms( const VehicleState_t *snap,
                             uint8_t               out_data[8] );

/* Decoder for RX frame 0x200 */
bool CanProtocol_DecodeCommand( uint32_t       can_id,
                                const uint8_t *data,
                                uint8_t        dlc,
                                CanCommand_t  *out_cmd );

#ifdef __cplusplus
}
#endif

#endif /* CAN_PROTOCOL_H */
