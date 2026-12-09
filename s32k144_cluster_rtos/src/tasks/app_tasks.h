#ifndef APP_TASKS_H
#define APP_TASKS_H

#include <stdint.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "vehicle_state.h"

/* Task Handles used for direct-to-task notifications */
extern TaskHandle_t g_analogTaskHandle;
extern TaskHandle_t g_canTxTaskHandle;

/* 7 FreeRTOS Task Entry Points */
void SupervisorTask( void *pvParameters );
void DigitalInTask( void *pvParameters );
void AnalogInTask( void *pvParameters );
void CanRxTask( void *pvParameters );
void AlertTask( void *pvParameters );
void CanTxTask( void *pvParameters );
void StatusLedTask( void *pvParameters );

/* CAN Hardware Setup & Diagnostic Helpers (task_can.c) */
void CanApp_InitMailboxes( void );
bool CanApp_HasRecentActivity( void );

/* Atomic GPIO Output Helper (prevents RMW race on shared IP_PTD->PDOR) */
void App_WritePinAtomic( void * const gpio_base, uint32_t pin, uint8_t level );

/* Boot & Task Creation Helpers (main.c) */
bool App_CreateAllTasks( void );
void App_BootInitBeforeScheduler( void );

/* Step-testable CAN TX Context */
typedef struct
{
    TickType_t last_fast_tick;
    TickType_t next_fast_tick;
    TickType_t next_tpms_tick;
    uint16_t   prev_tx_period_ms;
    uint8_t    alive_cnt;
    bool       has_sent_fast;
    bool       pending_immediate_0x101;
    TickType_t mb_busy_since[CAN_TX_MB_COUNT];
    bool       mb_in_flight[CAN_TX_MB_COUNT];
} CanTxContext_t;

void CanTx_InitContext( CanTxContext_t *ctx, TickType_t now_tick );
TickType_t CanTx_ComputeWaitTicks( const CanTxContext_t *ctx, TickType_t now_tick );
void CanTx_StepOnce( CanTxContext_t *ctx, uint32_t notif_flags );

/*---------------------------------------------------------------------------
 * Deterministic Pure Helpers (exposed for host unit-test verification)
 *---------------------------------------------------------------------------*/

/* 8-channel 3-sample debounce state */
typedef struct
{
    uint8_t        stable_mask;
    uint8_t        cnt[8];
    GearPosition_t gear;
    bool           initialized;
} DigitalDebounceState_t;

typedef struct
{
    bool gear_or_switch_changed;
    bool ack_btn_pressed;
} DigitalStepEvents_t;

/* Bit layout in raw_active_mask:
 * bit0=SW2_GEAR, bit1=SW3_ACK, bit2=TURN_L, bit3=TURN_R,
 * bit4=HAZARD, bit5=EPB, bit6=SEATBELT, bit7=DOOR */
#define DIG_CH_BTN_GEAR     ( 0U )
#define DIG_CH_BTN_ACK      ( 1U )
#define DIG_CH_TURN_LEFT    ( 2U )
#define DIG_CH_TURN_RIGHT   ( 3U )
#define DIG_CH_HAZARD       ( 4U )
#define DIG_CH_EPB          ( 5U )
#define DIG_CH_SEATBELT     ( 6U )
#define DIG_CH_DOOR         ( 7U )

void Digital_StepDebounce( DigitalDebounceState_t *st,
                           uint8_t                 raw_active_mask,
                           DigitalStepEvents_t    *out_events );

/* Integer Q4 IIR filter (alpha = 0.25) & 12-bit ADC physical scaling */
typedef struct
{
    uint32_t filt_q4[APP_ADC_NUM_CHANNELS];
    bool     seeded[APP_ADC_NUM_CHANNELS];
} AnalogFilterState_t;

uint16_t Analog_FilterStepIirQ4( AnalogFilterState_t *st,
                                 uint8_t              ch_idx,
                                 uint16_t             raw_12bit );

void Analog_ScaleEngineering( const uint16_t filtered_raw[APP_ADC_NUM_CHANNELS],
                              uint16_t      *out_speed_x10,
                              uint16_t      *out_rpm,
                              int16_t       *out_coolant_c,
                              uint8_t       *out_fuel_pct );

/* Watchdog window evaluator (miss_cnt[i] <= 2 -> max 1500 ms < 2000 ms WDOG) */
bool Supervisor_StepWatchdog( uint32_t checkin_bits,
                              uint8_t  miss_cnt[WDOG_WORKER_COUNT] );

/* Step-testable Alert, CAN RX, & Status LED helpers */
void AlertTask_StepOnce( uint8_t    *io_ack_mask,
                         uint8_t    *io_prev_active,
                         uint8_t    *io_prev_ack,
                         uint8_t    *io_prev_unacked,
                         TickType_t *io_phase_origin_tick,
                         EventBits_t ev_bits,
                         TickType_t  now_tick );

bool CanRx_ProcessFrame( const CanFrame_t *rx_frame, uint32_t now_tick );

uint8_t StatusLed_ComputeBlueLevel( bool    bus_fault,
                                    bool    has_recent_activity,
                                    uint8_t tick_50ms_cnt );

#endif /* APP_TASKS_H */
