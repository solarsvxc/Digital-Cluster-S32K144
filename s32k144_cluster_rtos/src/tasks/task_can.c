#include "tasks/app_tasks.h"
#include "can_protocol.h"
#include "FlexCAN_Ip.h"
#include <string.h>

#define CAN_IMMEDIATE_RETRY_MS      ( 2U )

typedef enum
{
    MB_TX_SENT = 0U,
    MB_TX_DEFERRED_BUSY,
    MB_TX_ABORTED_OR_ERR
} MbTxResult_t;

TaskHandle_t g_canTxTaskHandle = NULL;

/* Dedicated RX buffer for MB3 (0x200 CLUSTER_CMD) */
static Flexcan_Ip_MsgBuffType s_rxMsgBuff;

/* ISR-to-Task volatile flags (no mutex inside ISR) */
static volatile uint32_t s_lastCanActivityTick = 0U;
static volatile bool     s_hasCanActivity      = false;
static volatile bool     s_isrBusErrorFlag     = false;
static volatile bool     s_isrTxSuccessFlag    = false;
static volatile bool     s_isrMbCompleted[CAN_TX_MB_COUNT] = { false, false, false };

static const Flexcan_Ip_DataInfoType s_stdFrameInfo =
{
    .msg_id_type = FLEXCAN_MSG_ID_STD,
    .data_length = CAN_FRAME_DLC,
    .fd_enable   = FALSE,
    .fd_padding  = 0U,
    .enable_brs  = FALSE,
    .is_remote   = FALSE,
    .is_polling  = FALSE
};

void CanApp_InitMailboxes( void )
{
    s_hasCanActivity   = false;
    s_isrBusErrorFlag  = false;
    s_isrTxSuccessFlag = false;

    (void)FlexCAN_Ip_ConfigRxMb( APP_CAN_INSTANCE,
                                 CAN_MB_RX_CLUSTER_CMD,
                                 &s_stdFrameInfo,
                                 CAN_ID_CLUSTER_CMD );

    (void)FlexCAN_Ip_SetStartMode( APP_CAN_INSTANCE );

    /* Arm MB3 in interrupt mode (isPolling = FALSE is mandatory) */
    (void)FlexCAN_Ip_Receive( APP_CAN_INSTANCE,
                              CAN_MB_RX_CLUSTER_CMD,
                              &s_rxMsgBuff,
                              FALSE );
}

bool CanApp_HasRecentActivity( void )
{
    uint32_t last_tick;
    uint32_t now_tick;

    if( !s_hasCanActivity )
    {
        return false;
    }

    /* Sample s_lastCanActivityTick BEFORE xTaskGetTickCount() to prevent preemption underflow */
    last_tick = s_lastCanActivityTick;
    now_tick  = ( uint32_t ) xTaskGetTickCount();
    return ( ( now_tick - last_tick ) <= pdMS_TO_TICKS( CAN_RX_ACTIVITY_LED_MS ) );
}

/*---------------------------------------------------------------------------
 * FlexCAN0 Data Callback (ISR Context, NVIC Priority = 6 >= 5)
 * Configured in S32CT Peripherals -> FlexCAN_Ip -> Callback
 *---------------------------------------------------------------------------*/
void Can0_Callback( uint8 instance,
                    Flexcan_Ip_EventType eventType,
                    uint32 buffIdx,
                    const Flexcan_Ip_StateType *flexcanState )
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    (void)flexcanState;

    if( instance != APP_CAN_INSTANCE )
    {
        return;
    }

    if( ( eventType == FLEXCAN_EVENT_RX_COMPLETE ) && ( buffIdx == CAN_MB_RX_CLUSTER_CMD ) )
    {
        CanFrame_t frame;
        frame.id  = s_rxMsgBuff.msgId;
        frame.dlc = ( s_rxMsgBuff.dataLen > CAN_FRAME_DLC ) ? CAN_FRAME_DLC : s_rxMsgBuff.dataLen;
        memcpy( frame.data, s_rxMsgBuff.data, CAN_FRAME_DLC );

        if( g_canRxQueue != NULL )
        {
            /* Non-blocking push; drops newest frame if queue is full */
            (void)xQueueSendFromISR( g_canRxQueue, &frame, &xHigherPriorityTaskWoken );
        }

        /* Immediately re-arm MB3 in interrupt mode (isPolling = FALSE) */
        (void)FlexCAN_Ip_Receive( APP_CAN_INSTANCE,
                                  CAN_MB_RX_CLUSTER_CMD,
                                  &s_rxMsgBuff,
                                  FALSE );

        s_lastCanActivityTick = xTaskGetTickCountFromISR();
        s_hasCanActivity      = true;
    }
    else if( eventType == FLEXCAN_EVENT_TX_COMPLETE )
    {
        if( buffIdx < CAN_TX_MB_COUNT )
        {
            s_isrMbCompleted[buffIdx] = true;
        }
        s_lastCanActivityTick = xTaskGetTickCountFromISR();
        s_hasCanActivity      = true;
        s_isrBusErrorFlag     = false;
        s_isrTxSuccessFlag    = true;
    }

    portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

/*---------------------------------------------------------------------------
 * FlexCAN0 Error / Bus-Off Callback (ISR Context, NVIC Priority = 6 >= 5)
 * Configured in S32CT Peripherals -> FlexCAN_Ip -> ErrorCallback
 *---------------------------------------------------------------------------*/
void Can0_ErrorCallback( uint8 instance,
                         Flexcan_Ip_EventType eventType,
                         uint32 u32ErrStatus,
                         const Flexcan_Ip_StateType *flexcanState )
{
    (void)eventType;
    (void)u32ErrStatus;
    (void)flexcanState;

    if( instance == APP_CAN_INSTANCE )
    {
        s_isrTxSuccessFlag = false;
        s_isrBusErrorFlag  = true;
    }
}

/*---------------------------------------------------------------------------
 * Non-blocking Mailbox TX Helper with 20 ms Stuck-BUSY Abort Recovery
 *---------------------------------------------------------------------------*/
static MbTxResult_t send_mailbox_guarded( uint8_t        mb_idx,
                                          uint32_t       msg_id,
                                          const uint8_t  payload[8],
                                          TickType_t     now_tick,
                                          TickType_t     mb_busy_since[CAN_TX_MB_COUNT],
                                          bool           mb_in_flight[CAN_TX_MB_COUNT] )
{
    Flexcan_Ip_StatusType st;

    if( s_isrMbCompleted[mb_idx] )
    {
        s_isrMbCompleted[mb_idx] = false;
        mb_in_flight[mb_idx]     = false;
    }

    st = FlexCAN_Ip_GetTransferStatus( APP_CAN_INSTANCE, mb_idx );

    if( st == FLEXCAN_STATUS_BUSY )
    {
        if( !mb_in_flight[mb_idx] )
        {
            /* First observation of BUSY: start 20 ms timeout window */
            mb_busy_since[mb_idx] = now_tick;
            mb_in_flight[mb_idx]  = true;
            return MB_TX_DEFERRED_BUSY;
        }

        if( ( now_tick - mb_busy_since[mb_idx] ) >= pdMS_TO_TICKS( CAN_MB_BUSY_TIMEOUT_MS ) )
        {
            (void)FlexCAN_Ip_AbortTransfer( APP_CAN_INSTANCE, mb_idx );
            mb_in_flight[mb_idx] = false;
            VehicleState_SetCanBusFault( true );
        }
        else
        {
            return MB_TX_DEFERRED_BUSY;
        }
    }
    else
    {
        mb_in_flight[mb_idx] = false;
    }

    if( FlexCAN_Ip_Send( APP_CAN_INSTANCE, mb_idx, &s_stdFrameInfo, msg_id, payload ) == FLEXCAN_STATUS_SUCCESS )
    {
        mb_busy_since[mb_idx] = now_tick;
        mb_in_flight[mb_idx]  = true;
        return MB_TX_SENT;
    }

    mb_in_flight[mb_idx] = false;
    VehicleState_SetCanBusFault( true );
    return MB_TX_ABORTED_OR_ERR;
}

bool CanRx_ProcessFrame( const CanFrame_t *rx_frame, uint32_t now_tick )
{
    CanClusterCmd_t cmd;

    if( ( rx_frame == NULL ) ||
        !CanProto_ParseClusterCmd0x200( rx_frame->id, rx_frame->dlc, rx_frame->data, &cmd ) )
    {
        return false;
    }

    switch( cmd.type )
    {
        case CAN_CMD_ACK_ALERT:
            (void)VehicleState_LatchCanAckRequest( cmd.ack_req_mask, now_tick );
            if( g_alertEvents != NULL )
            {
                (void)xEventGroupSetBits( g_alertEvents, EVT_ACK_CAN );
            }
            return true;

        case CAN_CMD_SET_RATE:
            (void)VehicleState_SetTxPeriod( cmd.rate_ms, now_tick );
            if( g_canTxTaskHandle != NULL )
            {
                /* Wake CanTxTask so a shorter tx_period_ms reschedules immediately */
                (void)xTaskNotify( g_canTxTaskHandle, 0U, eNoAction );
            }
            return true;

        case CAN_CMD_SET_SIM:
            if( VehicleState_ApplySimOverride( cmd.sim_field_id, cmd.sim_value, now_tick ) &&
                ( g_alertEvents != NULL ) )
            {
                (void)xEventGroupSetBits( g_alertEvents, EVT_ALERT_EVALUATE );
            }
            return true;

        case CAN_CMD_PING:
            (void)VehicleState_RecordPing( now_tick );
            return true;

        case CAN_CMD_NONE:
        default:
            return false;
    }
}

void CanRxTask( void *pvParameters )
{
    CanFrame_t rx_frame;

    (void)pvParameters;

    for( ;; )
    {
        if( ( g_canRxQueue != NULL ) &&
            ( xQueueReceive( g_canRxQueue, &rx_frame, pdMS_TO_TICKS( CAN_RX_WAIT_TIMEOUT_MS ) ) == pdPASS ) )
        {
            (void)CanRx_ProcessFrame( &rx_frame, ( uint32_t ) xTaskGetTickCount() );
        }

        if( g_wdogEvents != NULL )
        {
            (void)xEventGroupSetBits( g_wdogEvents, WDOG_BIT_CAN_RX );
        }
    }
}

void CanTx_InitContext( CanTxContext_t *ctx, TickType_t now_tick )
{
    if( ctx == NULL )
    {
        return;
    }

    memset( ctx, 0, sizeof( *ctx ) );
    ctx->last_fast_tick    = now_tick;
    ctx->next_fast_tick    = now_tick;
    ctx->next_tpms_tick    = now_tick;
    ctx->prev_tx_period_ms = CAN_TX_PERIOD_DEFAULT_MS;
}

TickType_t CanTx_ComputeWaitTicks( const CanTxContext_t *ctx, TickType_t now_tick )
{
    TickType_t wait_fast = 0U;
    TickType_t wait_tpms = 0U;
    TickType_t wait_ticks;

    if( ctx == NULL )
    {
        return pdMS_TO_TICKS( CAN_TX_PERIOD_DEFAULT_MS );
    }

    if( ( int32_t ) ( ctx->next_fast_tick - now_tick ) > 0 )
    {
        wait_fast = ctx->next_fast_tick - now_tick;
    }
    if( ( int32_t ) ( ctx->next_tpms_tick - now_tick ) > 0 )
    {
        wait_tpms = ctx->next_tpms_tick - now_tick;
    }

    wait_ticks = ( wait_fast < wait_tpms ) ? wait_fast : wait_tpms;

    if( ctx->pending_immediate_0x101 &&
        ( wait_ticks > pdMS_TO_TICKS( CAN_IMMEDIATE_RETRY_MS ) ) )
    {
        wait_ticks = pdMS_TO_TICKS( CAN_IMMEDIATE_RETRY_MS );
    }

    return wait_ticks;
}

void CanTx_StepOnce( CanTxContext_t *ctx, uint32_t notif_flags )
{
    VehicleState_t snap;
    uint8_t        tx_buf[8];
    TickType_t     now;
    bool           due_fast;
    bool           due_tpms;
    bool           want_0x101;

    if( ctx == NULL )
    {
        return;
    }

    VehicleState_ResetDefaults( &snap );

    /* Sync mutually-exclusive ISR bus error / recovery flags into shared VehicleState */
    if( s_isrBusErrorFlag )
    {
        s_isrBusErrorFlag = false;
        VehicleState_SetCanBusFault( true );
    }
    else if( s_isrTxSuccessFlag )
    {
        s_isrTxSuccessFlag = false;
        VehicleState_SetCanBusFault( false );
    }

    now = xTaskGetTickCount();
    (void)VehicleState_GetSnapshot( &snap );

    /* Recompute deadline immediately if CMD_SET_RATE changed tx_period_ms after first TX */
    if( snap.tx_period_ms != ctx->prev_tx_period_ms )
    {
        ctx->prev_tx_period_ms = snap.tx_period_ms;
        if( ctx->has_sent_fast )
        {
            ctx->next_fast_tick = ctx->last_fast_tick + pdMS_TO_TICKS( snap.tx_period_ms );
        }
    }

    if( ( notif_flags & NOTIFY_TX_IMMEDIATE_0X101 ) != 0UL )
    {
        ctx->pending_immediate_0x101 = true;
    }

    due_fast   = ( ( int32_t ) ( now - ctx->next_fast_tick ) >= 0 );
    due_tpms   = ( ( int32_t ) ( now - ctx->next_tpms_tick ) >= 0 );
    want_0x101 = due_fast || ctx->pending_immediate_0x101;

    if( due_fast )
    {
        CanProto_PackPowertrain0x100( &snap, ctx->alive_cnt, tx_buf );
        ctx->alive_cnt = ( uint8_t ) ( ( ctx->alive_cnt + 1U ) & 0x0FU );
        (void)send_mailbox_guarded( CAN_MB_TX_POWERTRAIN, CAN_ID_POWERTRAIN_STATUS,
                                    tx_buf, now, ctx->mb_busy_since, ctx->mb_in_flight );

        ctx->has_sent_fast  = true;
        ctx->last_fast_tick = now;
        ctx->next_fast_tick = now + pdMS_TO_TICKS( snap.tx_period_ms );
    }

    if( want_0x101 )
    {
        MbTxResult_t res;
        CanProto_PackTelltales0x101( &snap, tx_buf );
        res = send_mailbox_guarded( CAN_MB_TX_TELLTALES, CAN_ID_BODY_TELLTALES,
                                    tx_buf, now, ctx->mb_busy_since, ctx->mb_in_flight );

        if( res != MB_TX_DEFERRED_BUSY )
        {
            ctx->pending_immediate_0x101 = false;
        }
    }

    if( due_tpms )
    {
        CanProto_PackTpms0x102( &snap, tx_buf );
        (void)send_mailbox_guarded( CAN_MB_TX_TPMS, CAN_ID_TPMS_PRESSURE,
                                    tx_buf, now, ctx->mb_busy_since, ctx->mb_in_flight );

        ctx->next_tpms_tick = now + pdMS_TO_TICKS( CAN_TX_TPMS_PERIOD_MS );
    }
}

void CanTxTask( void *pvParameters )
{
    CanTxContext_t ctx;

    (void)pvParameters;
    CanTx_InitContext( &ctx, xTaskGetTickCount() );

    for( ;; )
    {
        TickType_t wait_ticks  = CanTx_ComputeWaitTicks( &ctx, xTaskGetTickCount() );
        uint32_t   notif_flags = 0U;

        (void)xTaskNotifyWait( 0U, 0xFFFFFFFFUL, &notif_flags, wait_ticks );
        CanTx_StepOnce( &ctx, notif_flags );

        if( g_wdogEvents != NULL )
        {
            (void)xEventGroupSetBits( g_wdogEvents, WDOG_BIT_CAN_TX );
        }
    }
}
