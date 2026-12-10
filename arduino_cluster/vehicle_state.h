#ifndef VEHICLE_STATE_H
#define VEHICLE_STATE_H

#include <stdint.h>
#include <stdbool.h>
#include "app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Gear positions matching CAN 0x100 Byte 7 [1:0] & TelemetryStore.qml */
typedef enum
{
    GEAR_POS_P = 0U,
    GEAR_POS_R = 1U,
    GEAR_POS_N = 2U,
    GEAR_POS_D = 3U
} GearPosition_t;

/* Door bitmask in CAN 0x101 Byte 1 [3:0] */
#define DOOR_MASK_FL                ( 1U << 0U )
#define DOOR_MASK_FR                ( 1U << 1U )
#define DOOR_MASK_RL                ( 1U << 2U )
#define DOOR_MASK_RR                ( 1U << 3U )

/* Simulation Override Bitmask (override_mask) */
#define OVR_BIT_BATTERY             ( 1U << 0U )
#define OVR_BIT_TPMS_FL             ( 1U << 1U )
#define OVR_BIT_TPMS_FR             ( 1U << 2U )
#define OVR_BIT_TPMS_RL             ( 1U << 3U )
#define OVR_BIT_TPMS_RR             ( 1U << 4U )
#define OVR_BIT_SPEED               ( 1U << 5U )
#define OVR_BIT_RPM                 ( 1U << 6U )
#define OVR_BIT_COOLANT             ( 1U << 7U )
#define OVR_BIT_FUEL                ( 1U << 8U )

/* Shared Vehicle Telemetry & Diagnostic State */
typedef struct
{
    uint16_t       speed_x10;           /* 0..2400 (0.1 km/h)          */
    uint16_t       rpm;                 /* 0..8000 RPM                 */
    int16_t        coolant_temp_c;      /* 50..130 degC                */
    uint8_t        fuel_pct;            /* 0..100 %                    */
    uint8_t        battery_x10;         /* 100..155 (0.1 V, def 138)   */
    GearPosition_t gear;                /* P, R, N, D                  */

    bool           turn_left;
    bool           turn_right;
    bool           hazard_light;
    bool           parking_brake;
    bool           seat_belt_alert;     /* true = unbuckled            */
    bool           door_alert;          /* true = door open            */
    uint8_t        doors_mask;          /* bit0=FL..bit3=RR            */

    uint8_t        tpms_fl_x2;          /* def 66 (33.0 PSI)           */
    uint8_t        tpms_fr_x2;          /* def 66 (33.0 PSI)           */
    uint8_t        tpms_rl_x2;          /* def 64 (32.0 PSI)           */
    uint8_t        tpms_rr_x2;          /* def 64 (32.0 PSI)           */

    uint8_t        alert_mask;          /* 7-bit active P1 faults      */
    uint8_t        ack_mask;            /* 7-bit acknowledged P1       */
    uint8_t        pending_can_ack_req; /* Requested ACK mask via CAN  */

    uint16_t       override_mask;       /* OVR_BIT_* locked by SET_SIM */
    uint16_t       tx_period_ms;        /* 20..1000 ms (def 50 ms)     */
    uint32_t       last_rx_ms;          /* millis() of last 0x200 RX   */
    bool           can_bus_fault;       /* Set on MCP2515 TX/Bus fault */
} VehicleState_t;

void VehicleState_ResetDefaults( VehicleState_t *state );
void VehicleState_UpdateAnalog( VehicleState_t *state,
                                uint16_t speed_x10,
                                uint16_t rpm,
                                int16_t  coolant_c,
                                uint8_t  fuel_pct );
bool VehicleState_UpdateDigital( VehicleState_t *state,
                                 GearPosition_t gear,
                                 bool turn_left,
                                 bool turn_right,
                                 bool hazard_light,
                                 bool parking_brake,
                                 bool seat_belt_alert,
                                 bool door_alert );
void VehicleState_UpdateAlerts( VehicleState_t *state, uint8_t alert_mask, uint8_t ack_mask );
void VehicleState_LatchCanAckRequest( VehicleState_t *state, uint8_t req_mask, uint32_t rx_ms );
uint8_t VehicleState_ConsumeCanAckRequest( VehicleState_t *state );
void VehicleState_SetTxPeriod( VehicleState_t *state, uint16_t period_ms, uint32_t rx_ms );
void VehicleState_ApplySimOverride( VehicleState_t *state, uint8_t field_id, uint16_t value, uint32_t rx_ms );
void VehicleState_RecordPing( VehicleState_t *state, uint32_t rx_ms );

#ifdef __cplusplus
}
#endif

#endif /* VEHICLE_STATE_H */
