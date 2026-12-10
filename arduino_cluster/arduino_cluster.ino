#include <Arduino.h>
#include <avr/wdt.h>

#include "app_config.h"
#include "vehicle_state.h"
#include "can_protocol.h"
#include "alert_logic.h"
#include "mcp2515_driver.h"

/* ============================================================================
 * Global ECU State & MCP2515 Instance
 * ============================================================================ */
static VehicleState_t g_state;
static Mcp2515Driver  g_can( PIN_MCP2515_CS );
static bool           g_canReady = false;

/* IIR-filtered ADC state (fixed-point Q0, alpha = 0.25) */
static uint16_t s_adcFilt[4] = { 0U, 0U, 0U, 0U };
static bool     s_adcPrimed  = false;

/* Debounce states for 8 digital inputs (2 buttons + 6 switches) */
struct DebounceInput
{
    uint8_t pin;
    bool    stableActive;
    uint8_t counter;
};

static DebounceInput s_inputs[8] = {
    { PIN_BTN_GEAR_NEXT,    false, 0U },
    { PIN_BTN_ALERT_ACK,    false, 0U },
    { PIN_SW_TURN_LEFT,     false, 0U },
    { PIN_SW_TURN_RIGHT,    false, 0U },
    { PIN_SW_HAZARD,        false, 0U },
    { PIN_SW_PARKING_BRAKE, false, 0U },
    { PIN_SW_SEAT_BELT,     false, 0U },
    { PIN_SW_DOOR,          false, 0U }
};

/* Scheduler timestamps & runtime flags */
static uint32_t s_lastDigitalMs    = 0UL;
static uint32_t s_lastAnalogMs     = 0UL;
static uint32_t s_lastAlertMs      = 0UL;
static uint32_t s_lastCanTxMs      = 0UL;
static uint32_t s_lastTpmsTxMs     = 0UL;
static uint32_t s_lastHeartbeatMs  = 0UL;
static uint32_t s_lastCanRetryMs   = 0UL;
static uint32_t s_alertStartMs     = 0UL;

static uint8_t  s_aliveCounter     = 0U;
static uint8_t  s_prevAckMask      = 0U;
static bool     s_localAckPending  = false;
static bool     s_txTelltalesNow   = false;
static bool     s_heartbeatOn      = false;
static AlertHwMode_t s_prevHwMode  = ALERT_HW_IDLE_OFF;

/* ============================================================================
 * Helper Functions
 * ============================================================================ */
static uint16_t iirFilter( uint16_t prev, uint16_t sample )
{
    /* alpha = 0.25: (3 * prev + sample + 2) / 4 */
    return ( uint16_t ) ( ( ( uint32_t ) prev * 3UL + ( uint32_t ) sample + 2UL ) >> 2U );
}

static uint16_t scaleAdc( uint16_t raw, uint16_t outMin, uint16_t outMax )
{
    uint32_t span = ( uint32_t ) ( outMax - outMin );
    return ( uint16_t ) ( outMin + ( ( ( uint32_t ) raw * span + ( ADC_MAX_COUNTS / 2U ) ) / ADC_MAX_COUNTS ) );
}

static void stepDigitalInputs( void )
{
    bool prevGearBtn = s_inputs[0].stableActive;
    bool prevAckBtn  = s_inputs[1].stableActive;

    for( uint8_t i = 0U; i < 8U; i++ )
    {
        bool rawActive = ( digitalRead( s_inputs[i].pin ) == LOW );
        if( rawActive == s_inputs[i].stableActive )
        {
            s_inputs[i].counter = 0U;
        }
        else
        {
            s_inputs[i].counter++;
            if( s_inputs[i].counter >= DIGITAL_DEBOUNCE_TICKS )
            {
                s_inputs[i].stableActive = rawActive;
                s_inputs[i].counter      = 0U;
            }
        }
    }

    /* Rising edge on Gear button: P -> R -> N -> D -> P */
    GearPosition_t nextGear = g_state.gear;
    if( !prevGearBtn && s_inputs[0].stableActive )
    {
        nextGear = ( GearPosition_t ) ( ( ( uint8_t ) g_state.gear + 1U ) & 0x03U );
    }

    /* Rising edge on ACK button */
    if( !prevAckBtn && s_inputs[1].stableActive )
    {
        s_localAckPending = true;
    }

    bool changed = VehicleState_UpdateDigital( &g_state,
                                               nextGear,
                                               s_inputs[2].stableActive,
                                               s_inputs[3].stableActive,
                                               s_inputs[4].stableActive,
                                               s_inputs[5].stableActive,
                                               s_inputs[6].stableActive,
                                               s_inputs[7].stableActive );
    if( changed )
    {
        s_txTelltalesNow = true;
    }
}

static void stepAnalogInputs( void )
{
    const uint8_t pins[4] = { PIN_ADC_SPEED, PIN_ADC_RPM, PIN_ADC_COOLANT, PIN_ADC_FUEL };

    for( uint8_t i = 0U; i < 4U; i++ )
    {
        uint16_t raw = ( uint16_t ) analogRead( pins[i] );
        if( !s_adcPrimed )
        {
            s_adcFilt[i] = raw;
        }
        else
        {
            s_adcFilt[i] = iirFilter( s_adcFilt[i], raw );
        }
    }
    s_adcPrimed = true;

    uint16_t speedX10 = scaleAdc( s_adcFilt[0], 0U, SPEED_MAX_X10 );
    uint16_t rpm      = scaleAdc( s_adcFilt[1], 0U, RPM_MAX );
    int16_t  coolantC = ( int16_t ) scaleAdc( s_adcFilt[2], ( uint16_t ) COOLANT_MIN_C, ( uint16_t ) COOLANT_MAX_C );
    uint8_t  fuelPct  = ( uint8_t ) scaleAdc( s_adcFilt[3], 0U, FUEL_MAX_PCT );

    VehicleState_UpdateAnalog( &g_state, speedX10, rpm, coolantC, fuelPct );
}

static void stepAlertLogic( uint32_t nowMs )
{
    uint8_t ackReq = VehicleState_ConsumeCanAckRequest( &g_state );
    if( s_localAckPending )
    {
        ackReq |= P1_ALL_MASK;
        s_localAckPending = false;
    }

    AlertEvaluation_t eval;
    AlertLogic_Step( &g_state, s_prevAckMask, ackReq, &eval );

    bool alertChanged = ( eval.active_mask != g_state.alert_mask ) ||
                        ( eval.ack_mask != g_state.ack_mask );

    s_prevAckMask = eval.ack_mask;
    VehicleState_UpdateAlerts( &g_state, eval.active_mask, eval.ack_mask );

    if( ( eval.hw_mode == ALERT_HW_UNACKED_ACTIVE ) && ( s_prevHwMode != ALERT_HW_UNACKED_ACTIVE ) )
    {
        s_alertStartMs = nowMs;
    }
    s_prevHwMode = eval.hw_mode;

    uint8_t redLed = LED_ACTIVE_OFF;
    uint8_t buzzer = BUZZER_ACTIVE_OFF;
    AlertLogic_ComputePinStates( eval.hw_mode, nowMs - s_alertStartMs, &redLed, &buzzer );

    digitalWrite( PIN_LED_ALERT_RED, redLed );
    digitalWrite( PIN_BUZZER_OUT, buzzer );

    if( alertChanged )
    {
        s_txTelltalesNow = true;
    }
}

static void processCanRx( uint32_t nowMs )
{
    if( !g_canReady )
    {
        return;
    }

    uint32_t rxId = 0UL;
    uint8_t  rxData[8];
    uint8_t  rxDlc = 0U;

    /* Drain up to 4 pending frames per loop iteration */
    for( uint8_t n = 0U; n < 4U; n++ )
    {
        if( !g_can.readStdFrame( &rxId, rxData, &rxDlc ) )
        {
            break;
        }

        CanCommand_t cmd;
        if( !CanProtocol_DecodeCommand( rxId, rxData, rxDlc, &cmd ) )
        {
            continue;
        }

        switch( cmd.type )
        {
            case CAN_CMD_ACK_ALERT:
                VehicleState_LatchCanAckRequest( &g_state, cmd.ack_mask, nowMs );
                break;

            case CAN_CMD_SET_RATE:
                VehicleState_SetTxPeriod( &g_state, cmd.rate_ms, nowMs );
                break;

            case CAN_CMD_SET_SIM:
                VehicleState_ApplySimOverride( &g_state, cmd.sim_field_id, cmd.sim_value, nowMs );
                s_txTelltalesNow = true;
                break;

            case CAN_CMD_PING:
                VehicleState_RecordPing( &g_state, nowMs );
                break;

            default:
                break;
        }
    }
}

static void stepCanTx( uint32_t nowMs )
{
    if( !g_canReady )
    {
        g_state.can_bus_fault = true;
        if( ( nowMs - s_lastCanRetryMs ) >= 1000UL )
        {
            s_lastCanRetryMs = nowMs;
            g_canReady = g_can.begin500kbps( MCP2515_CLOCK_MHZ );
        }
        return;
    }

    uint8_t eflg = g_can.readErrorFlags();
    if( ( eflg & 0xC0U ) != 0U )
    {
        g_can.clearRxOverflow();
    }
    bool hwErr = ( ( eflg & 0x38U ) != 0U ); /* TXBO | TXEP | RXEP */

    bool periodicDue = ( ( nowMs - s_lastCanTxMs ) >= ( uint32_t ) g_state.tx_period_ms );
    bool tpmsDue     = ( ( nowMs - s_lastTpmsTxMs ) >= CAN_TPMS_PERIOD_MS );
    bool txOk        = true;

    if( periodicDue )
    {
        s_lastCanTxMs = nowMs;
        uint8_t frame100[8];
        CanProtocol_EncodePowertrain( &g_state, s_aliveCounter, frame100 );
        s_aliveCounter = ( uint8_t ) ( ( s_aliveCounter + 1U ) & 0x0FU );
        txOk = g_can.sendStdFrame( CAN_ID_POWERTRAIN, frame100, 8U ) && txOk;
    }

    if( periodicDue || s_txTelltalesNow )
    {
        s_txTelltalesNow = false;
        uint8_t frame101[8];
        CanProtocol_EncodeTelltales( &g_state, frame101 );
        txOk = g_can.sendStdFrame( CAN_ID_TELLTALES, frame101, 8U ) && txOk;
    }

    if( tpmsDue )
    {
        s_lastTpmsTxMs = nowMs;
        uint8_t frame102[8];
        CanProtocol_EncodeTpms( &g_state, frame102 );
        txOk = g_can.sendStdFrame( CAN_ID_TPMS, frame102, 8U ) && txOk;
    }

    g_state.can_bus_fault = hwErr || ( !txOk );
}

static void stepStatusLeds( uint32_t nowMs )
{
    /* Green/Built-in LED: 1 Hz Heartbeat */
    if( ( nowMs - s_lastHeartbeatMs ) >= PERIOD_HEARTBEAT_HALF_MS )
    {
        s_lastHeartbeatMs = nowMs;
        s_heartbeatOn = !s_heartbeatOn;
        digitalWrite( PIN_LED_HEARTBEAT, s_heartbeatOn ? LED_ACTIVE_ON : LED_ACTIVE_OFF );
    }

    /* Blue CAN LED: Steady ON when healthy, 4 Hz blink on bus fault */
    if( g_state.can_bus_fault )
    {
        bool blinkOn = ( ( nowMs % ( LED_BLINK_4HZ_HALF_MS * 2UL ) ) < LED_BLINK_4HZ_HALF_MS );
        digitalWrite( PIN_LED_CAN_BLUE, blinkOn ? LED_ACTIVE_ON : LED_ACTIVE_OFF );
    }
    else
    {
        digitalWrite( PIN_LED_CAN_BLUE, LED_ACTIVE_ON );
    }
}

static void pollSerialConsole( void )
{
    while( Serial.available() > 0 )
    {
        int ch = Serial.read();
        if( ch == 'g' || ch == 'G' )
        {
            g_state.gear = ( GearPosition_t ) ( ( ( uint8_t ) g_state.gear + 1U ) & 0x03U );
            s_txTelltalesNow = true;
            Serial.print( F( "[CLI] Gear -> " ) );
            Serial.println( ( uint8_t ) g_state.gear );
        }
        else if( ch == 'a' || ch == 'A' )
        {
            s_localAckPending = true;
            Serial.println( F( "[CLI] Local P1 ACK triggered" ) );
        }
        else if( ch == 's' || ch == 'S' )
        {
            Serial.print( F( "[STAT] spd=" ) );
            Serial.print( g_state.speed_x10 / 10U );
            Serial.print( '.' );
            Serial.print( g_state.speed_x10 % 10U );
            Serial.print( F( " rpm=" ) );
            Serial.print( g_state.rpm );
            Serial.print( F( " temp=" ) );
            Serial.print( g_state.coolant_temp_c );
            Serial.print( F( " fuel=" ) );
            Serial.print( g_state.fuel_pct );
            Serial.print( F( " gear=" ) );
            Serial.print( ( uint8_t ) g_state.gear );
            Serial.print( F( " alert=0x" ) );
            Serial.print( g_state.alert_mask, HEX );
            Serial.print( F( " canFault=" ) );
            Serial.println( g_state.can_bus_fault ? 1 : 0 );
        }
    }
}

/* ============================================================================
 * Arduino Entry Points
 * ============================================================================ */
void setup( void )
{
    wdt_disable();

    Serial.begin( 115200UL );
    Serial.println( F( "=== Digital Cluster ECU (Arduino Mega 2560 + MCP2515 500 kbps) ===" ) );

    VehicleState_ResetDefaults( &g_state );

    /* Configure digital inputs with internal pull-up resistors */
    for( uint8_t i = 0U; i < 8U; i++ )
    {
        pinMode( s_inputs[i].pin, INPUT_PULLUP );
    }
    pinMode( PIN_MCP2515_INT, INPUT_PULLUP );

    /* Configure local indicator outputs */
    pinMode( PIN_LED_HEARTBEAT, OUTPUT );
    pinMode( PIN_LED_ALERT_RED, OUTPUT );
    pinMode( PIN_LED_CAN_BLUE, OUTPUT );
    pinMode( PIN_BUZZER_OUT, OUTPUT );

    digitalWrite( PIN_LED_HEARTBEAT, LED_ACTIVE_OFF );
    digitalWrite( PIN_LED_ALERT_RED, LED_ACTIVE_OFF );
    digitalWrite( PIN_LED_CAN_BLUE, LED_ACTIVE_OFF );
    digitalWrite( PIN_BUZZER_OUT, BUZZER_ACTIVE_OFF );

    /* Initialize MCP2515 CAN controller at 500 kbps */
    g_canReady = g_can.begin500kbps( MCP2515_CLOCK_MHZ );
    if( g_canReady )
    {
        Serial.println( F( "[CAN] MCP2515 initialized at 500 kbps (Normal Mode)" ) );
    }
    else
    {
        Serial.println( F( "[CAN] MCP2515 init failed - check SPI wiring & crystal MHz; will retry" ) );
        g_state.can_bus_fault = true;
    }

    uint32_t now = millis();
    s_lastDigitalMs   = now;
    s_lastAnalogMs    = now;
    s_lastAlertMs     = now;
    s_lastCanTxMs     = now;
    s_lastTpmsTxMs    = now;
    s_lastHeartbeatMs = now;
    s_lastCanRetryMs  = now;

    /* Enable 2-second hardware Watchdog Timer */
    wdt_enable( WDTO_2S );
}

void loop( void )
{
    uint32_t nowMs = millis();

    processCanRx( nowMs );

    if( ( nowMs - s_lastDigitalMs ) >= PERIOD_DIGITAL_MS )
    {
        s_lastDigitalMs = nowMs;
        stepDigitalInputs();
    }

    if( ( nowMs - s_lastAnalogMs ) >= PERIOD_ANALOG_MS )
    {
        s_lastAnalogMs = nowMs;
        stepAnalogInputs();
    }

    if( ( nowMs - s_lastAlertMs ) >= PERIOD_ALERT_MS )
    {
        s_lastAlertMs = nowMs;
        stepAlertLogic( nowMs );
    }

    stepCanTx( nowMs );
    stepStatusLeds( nowMs );
    pollSerialConsole();

    wdt_reset();
}
