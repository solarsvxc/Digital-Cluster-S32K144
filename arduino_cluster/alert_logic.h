#ifndef ALERT_LOGIC_H
#define ALERT_LOGIC_H

#include <stdint.h>
#include <stdbool.h>
#include "vehicle_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    ALERT_HW_IDLE_OFF       = 0U,
    ALERT_HW_UNACKED_ACTIVE = 1U,
    ALERT_HW_ACKED_STEADY   = 2U
} AlertHwMode_t;

typedef struct
{
    uint8_t       active_mask;
    uint8_t       ack_mask;
    uint8_t       unacked_mask;
    AlertHwMode_t hw_mode;
} AlertEvaluation_t;

uint8_t AlertLogic_EvaluateP1( const VehicleState_t *snap );

void AlertLogic_Step( const VehicleState_t *snap,
                      uint8_t               prev_ack_mask,
                      uint8_t               ack_req_mask,
                      AlertEvaluation_t    *out_eval );

void AlertLogic_ComputePinStates( AlertHwMode_t hw_mode,
                                  uint32_t      elapsed_ms,
                                  uint8_t      *out_red_led_level,
                                  uint8_t      *out_buzzer_level );

#ifdef __cplusplus
}
#endif

#endif /* ALERT_LOGIC_H */
