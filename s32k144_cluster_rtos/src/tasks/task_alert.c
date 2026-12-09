#include "tasks/app_tasks.h"
#include "alert_logic.h"
#include "Gpio_Dio_Ip.h"

/*---------------------------------------------------------------------------
 * AlertTask (Priority 3, Event-driven / 50 ms periodic timeout)
 * Exclusive hardware owner of:
 *   - PTD15 (Red LED, active-low)
 *   - PTE0  (External Buzzer on J3-06, active-high)
 *---------------------------------------------------------------------------*/
void AlertTask_StepOnce( uint8_t    *io_ack_mask,
                         uint8_t    *io_prev_active,
                         uint8_t    *io_prev_ack,
                         uint8_t    *io_prev_unacked,
                         TickType_t *io_phase_origin_tick,
                         EventBits_t ev_bits,
                         TickType_t  now_tick )
{
    VehicleState_t    snap;
    AlertEvaluation_t eval;
    uint8_t           ack_req_mask = 0U;
    uint8_t           red_level    = LED_ACTIVE_OFF;
    uint8_t           buzzer_level = BUZZER_ACTIVE_OFF;
    uint32_t          elapsed_ms;

    if( ( io_ack_mask == NULL ) || ( io_prev_active == NULL ) ||
        ( io_prev_ack == NULL ) || ( io_prev_unacked == NULL ) ||
        ( io_phase_origin_tick == NULL ) )
    {
        return;
    }

    VehicleState_ResetDefaults( &snap );

    if( ( ev_bits & EVT_ACK_BTN ) != 0U )
    {
        ack_req_mask |= P1_ALL_MASK;
    }
    if( ( ev_bits & EVT_ACK_CAN ) != 0U )
    {
        ack_req_mask |= VehicleState_ConsumeCanAckRequest();
    }

    if( VehicleState_GetSnapshot( &snap ) )
    {
        AlertLogic_Step( &snap, *io_ack_mask, ack_req_mask, &eval );
        *io_ack_mask = eval.ack_mask;

        if( ( *io_prev_unacked == 0U ) && ( eval.unacked_mask != 0U ) )
        {
            /* Start fresh beep/blink phase immediately when a new unacked P1 fires */
            *io_phase_origin_tick = now_tick;
        }
        *io_prev_unacked = eval.unacked_mask;

        (void)VehicleState_UpdateAlerts( eval.active_mask, eval.ack_mask );

        if( ( eval.active_mask != *io_prev_active ) || ( eval.ack_mask != *io_prev_ack ) )
        {
            *io_prev_active = eval.active_mask;
            *io_prev_ack    = eval.ack_mask;
            if( g_canTxTaskHandle != NULL )
            {
                (void)xTaskNotify( g_canTxTaskHandle, NOTIFY_TX_IMMEDIATE_0X101, eSetBits );
            }
        }

        elapsed_ms = ( uint32_t ) ( now_tick - *io_phase_origin_tick );
        AlertLogic_ComputePinStates( eval.hw_mode, elapsed_ms, &red_level, &buzzer_level );

        App_WritePinAtomic( IP_PTD, LED_RED_ALERT_PIN, red_level );
        App_WritePinAtomic( IP_PTE, BUZZER_OUT_PIN,    buzzer_level );
    }
}

void AlertTask( void *pvParameters )
{
    uint8_t    ack_mask          = 0U;
    uint8_t    prev_active       = 0U;
    uint8_t    prev_ack          = 0U;
    uint8_t    prev_unacked      = 0U;
    TickType_t phase_origin_tick = 0U;

    (void)pvParameters;

    /* Safe initial state: Red LED OFF, Buzzer OFF */
    App_WritePinAtomic( IP_PTD, LED_RED_ALERT_PIN, LED_ACTIVE_OFF );
    App_WritePinAtomic( IP_PTE, BUZZER_OUT_PIN,    BUZZER_ACTIVE_OFF );

    for( ;; )
    {
        EventBits_t ev_bits = 0U;

        if( g_alertEvents != NULL )
        {
            ev_bits = xEventGroupWaitBits( g_alertEvents,
                                           EVT_ALERT_ALL_BITS,
                                           pdTRUE,
                                           pdFALSE,
                                           pdMS_TO_TICKS( ALERT_TASK_PERIOD_MS ) );
        }
        else
        {
            vTaskDelay( pdMS_TO_TICKS( ALERT_TASK_PERIOD_MS ) );
        }

        AlertTask_StepOnce( &ack_mask,
                            &prev_active,
                            &prev_ack,
                            &prev_unacked,
                            &phase_origin_tick,
                            ev_bits,
                            xTaskGetTickCount() );

        if( g_wdogEvents != NULL )
        {
            (void)xEventGroupSetBits( g_wdogEvents, WDOG_BIT_ALERT );
        }
    }
}
