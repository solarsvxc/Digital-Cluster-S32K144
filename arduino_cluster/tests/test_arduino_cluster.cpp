#include <cassert>
#include <cstdio>
#include <cstring>

#include "../app_config.h"
#include "../vehicle_state.h"
#include "../can_protocol.h"
#include "../alert_logic.h"

static void test_can_protocol_encode_decode( void )
{
    VehicleState_t st;
    VehicleState_ResetDefaults( &st );

    uint8_t f100[8];
    CanProtocol_EncodePowertrain( &st, 5U, f100 );
    assert( f100[0] == 0x00U && f100[1] == 0x00U ); /* speed 0.0 */
    assert( f100[2] == 0x00U && f100[3] == 0x00U ); /* rpm 0 */
    assert( f100[4] == ( uint8_t ) ( 88 + 40 ) );   /* coolant 88C -> 128 (0x80) */
    assert( f100[5] == 72U );                       /* fuel 72% */
    assert( f100[6] == 138U );                      /* battery 13.8V */
    assert( f100[7] == 0x50U );                     /* alive=5, gear=P(0) */

    uint8_t f102[8];
    CanProtocol_EncodeTpms( &st, f102 );
    assert( f102[0] == 66U && f102[1] == 66U );
    assert( f102[2] == 64U && f102[3] == 64U );
    assert( f102[4] == 0x00U ); /* All normal */

    /* Decode 0x200 ACK command */
    const uint8_t ackPayload[8] = { 0x01U, 0xFFU, 0, 0, 0, 0, 0, 0 };
    CanCommand_t cmd;
    assert( CanProtocol_DecodeCommand( CAN_ID_HMI_CMD, ackPayload, 8U, &cmd ) );
    assert( cmd.type == CAN_CMD_ACK_ALERT );
    assert( cmd.ack_mask == P1_ALL_MASK );

    /* Decode 0x200 SET_SIM RL = 42 (21.0 PSI -> Critical) */
    const uint8_t simPayload[8] = { 0x03U, 0x03U, 0x2AU, 0x00U, 0, 0, 0, 0 };
    assert( CanProtocol_DecodeCommand( CAN_ID_HMI_CMD, simPayload, 8U, &cmd ) );
    assert( cmd.type == CAN_CMD_SET_SIM );
    assert( cmd.sim_field_id == SIM_FIELD_TPMS_RL_X2 );
    assert( cmd.sim_value == 42U );

    VehicleState_ApplySimOverride( &st, cmd.sim_field_id, cmd.sim_value, 100UL );
    CanProtocol_EncodeTpms( &st, f102 );
    assert( f102[2] == 42U );
    assert( f102[4] == 0x20U ); /* RL Critical = bit[5:4] = 2 */

    /* Reject wrong CAN ID */
    assert( !CanProtocol_DecodeCommand( 0x100UL, ackPayload, 8U, &cmd ) );
}

static void test_alert_logic_and_ack( void )
{
    VehicleState_t st;
    VehicleState_ResetDefaults( &st );

    AlertEvaluation_t ev;
    AlertLogic_Step( &st, 0U, 0U, &ev );
    assert( ev.active_mask == 0U );
    assert( ev.hw_mode == ALERT_HW_IDLE_OFF );

    /* Trigger overheat (>= 115 C) */
    VehicleState_UpdateAnalog( &st, 600U, 2500U, 118, 50U );
    AlertLogic_Step( &st, 0U, 0U, &ev );
    assert( ev.active_mask == P1_BIT_OVERHEAT );
    assert( ev.hw_mode == ALERT_HW_UNACKED_ACTIVE );

    uint8_t led = 0U, buz = 0U;
    AlertLogic_ComputePinStates( ev.hw_mode, 50UL, &led, &buz );
    assert( led == LED_ACTIVE_ON && buz == BUZZER_ACTIVE_ON );
    AlertLogic_ComputePinStates( ev.hw_mode, 250UL, &led, &buz );
    assert( buz == BUZZER_ACTIVE_OFF );

    /* ACK silences buzzer and keeps LED steady */
    AlertLogic_Step( &st, 0U, P1_ALL_MASK, &ev );
    assert( ev.ack_mask == P1_BIT_OVERHEAT );
    assert( ev.hw_mode == ALERT_HW_ACKED_STEADY );
    AlertLogic_ComputePinStates( ev.hw_mode, 50UL, &led, &buz );
    assert( led == LED_ACTIVE_ON && buz == BUZZER_ACTIVE_OFF );

    /* Cool down clears ACK latch */
    VehicleState_UpdateAnalog( &st, 600U, 2500U, 90, 50U );
    AlertLogic_Step( &st, ev.ack_mask, 0U, &ev );
    assert( ev.active_mask == 0U && ev.ack_mask == 0U && ev.hw_mode == ALERT_HW_IDLE_OFF );
}

int main( void )
{
    test_can_protocol_encode_decode();
    test_alert_logic_and_ack();
    std::printf( "ALL ARDUINO CLUSTER TESTS PASSED!\n" );
    return 0;
}
