#ifndef STUB_FLEXCAN_IP_H
#define STUB_FLEXCAN_IP_H

#include "StandardTypes.h"

typedef enum
{
    FLEXCAN_STATUS_SUCCESS = 0U,
    FLEXCAN_STATUS_ERROR   = 1U,
    FLEXCAN_STATUS_BUSY    = 2U,
    FLEXCAN_STATUS_TIMEOUT = 3U
} Flexcan_Ip_StatusType;

typedef enum
{
    FLEXCAN_MSG_ID_STD = 0U,
    FLEXCAN_MSG_ID_EXT = 1U
} Flexcan_Ip_MsgIdType;

typedef enum
{
    FLEXCAN_EVENT_RX_COMPLETE = 0U,
    FLEXCAN_EVENT_TX_COMPLETE = 1U,
    FLEXCAN_EVENT_BUSOFF      = 2U,
    FLEXCAN_EVENT_ERROR       = 3U
} Flexcan_Ip_EventType;

typedef struct
{
    Flexcan_Ip_MsgIdType msg_id_type;
    uint32               data_length;
    boolean              fd_enable;
    uint8                fd_padding;
    boolean              enable_brs;
    boolean              is_remote;
    boolean              is_polling;
} Flexcan_Ip_DataInfoType;

typedef struct
{
    uint32 cs;
    uint32 msgId;
    uint8  data[64];
    uint8  dataLen;
} Flexcan_Ip_MsgBuffType;

typedef struct { uint32 stateDummy; } Flexcan_Ip_StateType;
typedef struct { uint32 cfgDummy; }   Flexcan_Ip_ConfigType;

extern Flexcan_Ip_StateType        FlexCAN_State0;
extern const Flexcan_Ip_ConfigType FlexCAN_Config0;

Flexcan_Ip_StatusType FlexCAN_Ip_Init( uint8 Flexcan_Ip_u8Instance,
                                       Flexcan_Ip_StateType * Flexcan_Ip_pState,
                                       const Flexcan_Ip_ConfigType * Flexcan_Ip_pData );

Flexcan_Ip_StatusType FlexCAN_Ip_ConfigRxMb( uint8 instance,
                                             uint8 mb_idx,
                                             const Flexcan_Ip_DataInfoType *rx_info,
                                             uint32 msg_id );

Flexcan_Ip_StatusType FlexCAN_Ip_SetStartMode( uint8 instance );

Flexcan_Ip_StatusType FlexCAN_Ip_Receive( uint8 instance,
                                          uint8 mb_idx,
                                          Flexcan_Ip_MsgBuffType *data,
                                          boolean isPolling );

Flexcan_Ip_StatusType FlexCAN_Ip_Send( uint8 instance,
                                       uint8 mb_idx,
                                       const Flexcan_Ip_DataInfoType *tx_info,
                                       uint32 msg_id,
                                       const uint8 *mb_data );

Flexcan_Ip_StatusType FlexCAN_Ip_GetTransferStatus( uint8 instance, uint8 mb_idx );
Flexcan_Ip_StatusType FlexCAN_Ip_AbortTransfer( uint8 instance, uint8 mb_idx );

/* RTD Callback prototypes implemented in task_can.c */
void Can0_Callback( uint8 instance,
                    Flexcan_Ip_EventType eventType,
                    uint32 buffIdx,
                    const Flexcan_Ip_StateType *flexcanState );
void Can0_ErrorCallback( uint8 instance,
                         Flexcan_Ip_EventType eventType,
                         uint32 u32ErrStatus,
                         const Flexcan_Ip_StateType *flexcanState );

/* Stub inspection helpers for tests */
void StubRtd_Reset( void );
void StubRtd_SetMbStatus( uint8 mb_idx, Flexcan_Ip_StatusType st );
uint32 StubRtd_GetCanSendCount( uint8 mb_idx );
uint32 StubRtd_GetUnprotectedPtdWrites( void );
bool StubRtd_WasIpcReadyBeforeIrqInit( void );

#endif
