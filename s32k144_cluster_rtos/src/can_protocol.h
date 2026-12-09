#ifndef CAN_PROTOCOL_H
#define CAN_PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>
#include "vehicle_state.h"

/* CAN 0x200 Command Types (Byte 0) */
typedef enum
{
    CAN_CMD_NONE      = 0x00U,
    CAN_CMD_ACK_ALERT = 0x01U,
    CAN_CMD_SET_RATE  = 0x02U,
    CAN_CMD_SET_SIM   = 0x03U,
    CAN_CMD_PING      = 0x04U
} CanCmdType_t;

/* CMD_SET_SIM Field Identifiers (Byte 1) */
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
} CanSimFieldId_t;

/* TPMS Per-Wheel 2-bit Status in 0x102 Byte 4 */
typedef enum
{
    TPMS_STATUS_NORMAL   = 0x00U,
    TPMS_STATUS_WARNING  = 0x01U,
    TPMS_STATUS_CRITICAL = 0x02U
} TpmsWheelStatus_t;

/* Decoded CAN 0x200 Command Output */
typedef struct
{
    CanCmdType_t type;
    uint8_t      ack_req_mask;  /* Valid when type == CAN_CMD_ACK_ALERT */
    uint16_t     rate_ms;       /* Clamped 20..1000 when CAN_CMD_SET_RATE */
    uint8_t      sim_field_id;  /* Valid when type == CAN_CMD_SET_SIM   */
    uint16_t     sim_value;     /* Valid when type == CAN_CMD_SET_SIM   */
} CanClusterCmd_t;

/* TX Frame Packers (DLC = 8, Little-Endian) */
void CanProto_PackPowertrain0x100( const VehicleState_t *snap,
                                   uint8_t               alive_counter,
                                   uint8_t               out_data[8] );

void CanProto_PackTelltales0x101( const VehicleState_t *snap,
                                  uint8_t               out_data[8] );

void CanProto_PackTpms0x102( const VehicleState_t *snap,
                             uint8_t               out_data[8] );

uint8_t CanProto_ClassifyTireStatus( uint8_t pressure_x2 );

/* RX Frame Decoder (ID = 0x200, DLC >= required bytes) */
bool CanProto_ParseClusterCmd0x200( uint32_t         can_id,
                                    uint8_t          dlc,
                                    const uint8_t   *data,
                                    CanClusterCmd_t *out_cmd );

#endif /* CAN_PROTOCOL_H */
