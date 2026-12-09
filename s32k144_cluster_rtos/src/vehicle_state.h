#ifndef VEHICLE_STATE_H
#define VEHICLE_STATE_H

#include <stdint.h>
#include <stdbool.h>
#include "app_config.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "event_groups.h"
#include "queue.h"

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

/* CAN RX Raw Frame item queued from FlexCAN0 ISR to CanRxTask (16 bytes) */
typedef struct
{
    uint32_t id;
    uint8_t  dlc;
    uint8_t  reserved[3];
    uint8_t  data[8];
} CanFrame_t;

/* Shared Vehicle Telemetry & Diagnostic State protected by g_stateMutex */
typedef struct
{
    /* Analog / Powertrain signals */
    uint16_t       speed_x10;           /* 0..2400 (0.1 km/h)          */
    uint16_t       rpm;                 /* 0..8000 RPM                 */
    int16_t        coolant_temp_c;      /* 50..130 degC                */
    uint8_t        fuel_pct;            /* 0..100 %                    */
    uint8_t        battery_x10;         /* 100..155 (0.1 V, def 138)   */
    GearPosition_t gear;                /* P, R, N, D                  */

    /* Body & Telltale digital signals */
    bool           turn_left;
    bool           turn_right;
    bool           hazard_light;
    bool           parking_brake;
    bool           seat_belt_alert;     /* true = unbuckled            */
    bool           door_alert;          /* true = door open            */
    uint8_t        doors_mask;          /* bit0=FL..bit3=RR            */

    /* Tire Pressure Monitoring System (0.5 PSI units) */
    uint8_t        tpms_fl_x2;          /* def 66 (33.0 PSI)           */
    uint8_t        tpms_fr_x2;          /* def 66 (33.0 PSI)           */
    uint8_t        tpms_rl_x2;          /* def 64 (32.0 PSI)           */
    uint8_t        tpms_rr_x2;          /* def 64 (32.0 PSI)           */

    /* Local P1 Alert & ACK status */
    uint8_t        alert_mask;          /* 7-bit active P1 faults      */
    uint8_t        ack_mask;            /* 7-bit acknowledged P1       */
    uint8_t        pending_can_ack_req; /* Requested ACK mask via CAN  */

    /* CAN Control, Override & Link Diagnostics */
    uint16_t       override_mask;       /* OVR_BIT_* locked by SET_SIM */
    uint16_t       tx_period_ms;        /* 20..1000 ms (def 50 ms)     */
    uint32_t       last_rx_tick;        /* Tick of last valid 0x200 RX */
    bool           can_bus_fault;       /* Set on MB timeout / Bus-Off */
} VehicleState_t;

/* Global IPC Objects */
extern SemaphoreHandle_t  g_stateMutex;
extern EventGroupHandle_t g_alertEvents;
extern EventGroupHandle_t g_wdogEvents;
extern QueueHandle_t      g_canRxQueue;

/* Lifecycle & Thread-Safe Accessors */
bool VehicleState_Init( void );
void VehicleState_ResetDefaults( VehicleState_t *state );
bool VehicleState_GetSnapshot( VehicleState_t *outSnap );

/* Scoped Mutators (acquire g_stateMutex internally with STATE_MUTEX_TIMEOUT_MS) */
bool VehicleState_UpdateAnalog( uint16_t speed_x10,
                                uint16_t rpm,
                                int16_t  coolant_c,
                                uint8_t  fuel_pct );

bool VehicleState_UpdateDigital( GearPosition_t gear,
                                 bool           turn_left,
                                 bool           turn_right,
                                 bool           hazard_light,
                                 bool           parking_brake,
                                 bool           seat_belt_alert,
                                 bool           door_alert );

bool VehicleState_UpdateAlerts( uint8_t alert_mask, uint8_t ack_mask );
bool VehicleState_LatchCanAckRequest( uint8_t req_mask, uint32_t rx_tick );
uint8_t VehicleState_ConsumeCanAckRequest( void );
bool VehicleState_SetTxPeriod( uint16_t period_ms, uint32_t rx_tick );
bool VehicleState_ApplySimOverride( uint8_t field_id, uint16_t value, uint32_t rx_tick );
bool VehicleState_RecordPing( uint32_t rx_tick );
void VehicleState_SetCanBusFault( bool fault );
bool VehicleState_GetCanBusFault( void );

#endif /* VEHICLE_STATE_H */
