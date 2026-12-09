#ifndef ALERT_LOGIC_H
#define ALERT_LOGIC_H

#include <stdint.h>
#include <stdbool.h>
#include "vehicle_state.h"

/* 7-bit Local P1 Critical Fault Bitmask (Synced 1:1 with TelemetryStore.qml) */
#define P1_BIT_OVERHEAT         ( 1U << 0U ) /* coolant_temp_c >= 115         */
#define P1_BIT_EPB_DRIVING      ( 1U << 1U ) /* parking_brake && speed > 0    */
#define P1_BIT_DOOR_DRIVING     ( 1U << 2U ) /* door && (speed > 0 || R || D) */
#define P1_BIT_TPMS_CRIT        ( 1U << 3U ) /* any tire < 26.0 or > 40.0 PSI */
#define P1_BIT_FUEL_CRIT        ( 1U << 4U ) /* fuel_pct <= 7 %               */
#define P1_BIT_SEATBELT_CRIT    ( 1U << 5U ) /* seat_belt && speed >= 15.0    */
#define P1_BIT_BATTERY_CRIT     ( 1U << 6U ) /* battery < 11.5V or > 15.2V    */
#define P1_ALL_MASK             ( 0x7FU )

typedef enum
{
    ALERT_HW_IDLE_OFF       = 0U, /* No P1 fault: Red LED OFF, Buzzer OFF         */
    ALERT_HW_ACKED_STEADY   = 1U, /* All P1 ACKed: Red LED steady ON, Buzzer OFF  */
    ALERT_HW_UNACKED_ACTIVE = 2U  /* Unacked P1: Red LED 4 Hz blink, Buzzer beeps */
} AlertHwMode_t;

typedef struct
{
    uint8_t       active_mask;
    uint8_t       ack_mask;
    uint8_t       unacked_mask;
    AlertHwMode_t hw_mode;
} AlertEvaluation_t;

/* Pure evaluators (safe to call without RTOS locks on a snapshot) */
uint8_t AlertLogic_EvaluateP1( const VehicleState_t *snap );

void AlertLogic_Step( const VehicleState_t *snap,
                      uint8_t               prev_ack_mask,
                      uint8_t               ack_req_mask,
                      AlertEvaluation_t    *out_eval );

/* Deterministic pin-level helper for elapsed_ms within cyclic AlertTask */
void AlertLogic_ComputePinStates( AlertHwMode_t hw_mode,
                                  uint32_t      elapsed_ms,
                                  uint8_t      *out_red_led_level,
                                  uint8_t      *out_buzzer_level );

#endif /* ALERT_LOGIC_H */
