#include "vehicle_state.h"
#include "can_protocol.h"
#include <string.h>

SemaphoreHandle_t  g_stateMutex  = NULL;
EventGroupHandle_t g_alertEvents = NULL;
EventGroupHandle_t g_wdogEvents  = NULL;
QueueHandle_t      g_canRxQueue  = NULL;

static VehicleState_t s_vehicleState;

static uint16_t clamp_u16( uint16_t val, uint16_t lo, uint16_t hi )
{
    if( val < lo ) { return lo; }
    if( val > hi ) { return hi; }
    return val;
}

void VehicleState_ResetDefaults( VehicleState_t *state )
{
    if( state == NULL )
    {
        return;
    }

    memset( state, 0, sizeof( *state ) );
    state->speed_x10      = 0U;
    state->rpm            = 0U;
    state->coolant_temp_c = 88;
    state->fuel_pct       = 72U;
    state->battery_x10    = BATTERY_X10_DEFAULT;
    state->gear           = GEAR_POS_P;
    state->parking_brake  = true;
    state->tpms_fl_x2     = TPMS_FL_X2_DEFAULT;
    state->tpms_fr_x2     = TPMS_FR_X2_DEFAULT;
    state->tpms_rl_x2     = TPMS_RL_X2_DEFAULT;
    state->tpms_rr_x2     = TPMS_RR_X2_DEFAULT;
    state->tx_period_ms   = CAN_TX_PERIOD_DEFAULT_MS;
}

bool VehicleState_Init( void )
{
    VehicleState_ResetDefaults( &s_vehicleState );

    g_stateMutex  = xSemaphoreCreateMutex();
    g_alertEvents = xEventGroupCreate();
    g_wdogEvents  = xEventGroupCreate();
    g_canRxQueue  = xQueueCreate( CAN_RX_QUEUE_LENGTH, sizeof( CanFrame_t ) );

    return ( g_stateMutex  != NULL ) &&
           ( g_alertEvents != NULL ) &&
           ( g_wdogEvents  != NULL ) &&
           ( g_canRxQueue  != NULL );
}

bool VehicleState_GetSnapshot( VehicleState_t *outSnap )
{
    if( ( outSnap == NULL ) || ( g_stateMutex == NULL ) )
    {
        return false;
    }

    if( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) != pdTRUE )
    {
        return false;
    }

    *outSnap = s_vehicleState;
    (void)xSemaphoreGive( g_stateMutex );
    return true;
}

bool VehicleState_UpdateAnalog( uint16_t speed_x10,
                                uint16_t rpm,
                                int16_t  coolant_c,
                                uint8_t  fuel_pct )
{
    if( ( g_stateMutex == NULL ) ||
        ( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) != pdTRUE ) )
    {
        return false;
    }

    if( ( s_vehicleState.override_mask & OVR_BIT_SPEED ) == 0U )
    {
        s_vehicleState.speed_x10 = clamp_u16( speed_x10, SPEED_X10_MIN, SPEED_X10_MAX );
    }
    if( ( s_vehicleState.override_mask & OVR_BIT_RPM ) == 0U )
    {
        s_vehicleState.rpm = clamp_u16( rpm, RPM_MIN, RPM_MAX );
    }
    if( ( s_vehicleState.override_mask & OVR_BIT_COOLANT ) == 0U )
    {
        if( coolant_c < COOLANT_TEMP_MIN_C ) { coolant_c = COOLANT_TEMP_MIN_C; }
        if( coolant_c > COOLANT_TEMP_MAX_C ) { coolant_c = COOLANT_TEMP_MAX_C; }
        s_vehicleState.coolant_temp_c = coolant_c;
    }
    if( ( s_vehicleState.override_mask & OVR_BIT_FUEL ) == 0U )
    {
        s_vehicleState.fuel_pct = ( fuel_pct > FUEL_PCT_MAX ) ? FUEL_PCT_MAX : fuel_pct;
    }

    (void)xSemaphoreGive( g_stateMutex );
    return true;
}

bool VehicleState_UpdateDigital( GearPosition_t gear,
                                 bool           turn_left,
                                 bool           turn_right,
                                 bool           hazard_light,
                                 bool           parking_brake,
                                 bool           seat_belt_alert,
                                 bool           door_alert )
{
    if( ( g_stateMutex == NULL ) ||
        ( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) != pdTRUE ) )
    {
        return false;
    }

    s_vehicleState.gear            = gear;
    s_vehicleState.turn_left       = turn_left;
    s_vehicleState.turn_right      = turn_right;
    s_vehicleState.hazard_light    = hazard_light;
    s_vehicleState.parking_brake   = parking_brake;
    s_vehicleState.seat_belt_alert = seat_belt_alert;
    s_vehicleState.door_alert      = door_alert;
    s_vehicleState.doors_mask      = door_alert ? DOOR_MASK_FL : 0U;

    (void)xSemaphoreGive( g_stateMutex );
    return true;
}

bool VehicleState_UpdateAlerts( uint8_t alert_mask, uint8_t ack_mask )
{
    if( ( g_stateMutex == NULL ) ||
        ( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) != pdTRUE ) )
    {
        return false;
    }

    s_vehicleState.alert_mask = ( uint8_t ) ( alert_mask & 0x7FU );
    s_vehicleState.ack_mask   = ( uint8_t ) ( ack_mask & 0x7FU );

    (void)xSemaphoreGive( g_stateMutex );
    return true;
}

bool VehicleState_LatchCanAckRequest( uint8_t req_mask, uint32_t rx_tick )
{
    if( ( g_stateMutex == NULL ) ||
        ( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) != pdTRUE ) )
    {
        return false;
    }

    s_vehicleState.pending_can_ack_req |= req_mask;
    s_vehicleState.last_rx_tick         = rx_tick;

    (void)xSemaphoreGive( g_stateMutex );
    return true;
}

uint8_t VehicleState_ConsumeCanAckRequest( void )
{
    uint8_t req = 0U;

    if( ( g_stateMutex == NULL ) ||
        ( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) != pdTRUE ) )
    {
        return 0U;
    }

    req = s_vehicleState.pending_can_ack_req;
    s_vehicleState.pending_can_ack_req = 0U;

    (void)xSemaphoreGive( g_stateMutex );
    return req;
}

bool VehicleState_SetTxPeriod( uint16_t period_ms, uint32_t rx_tick )
{
    if( ( g_stateMutex == NULL ) ||
        ( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) != pdTRUE ) )
    {
        return false;
    }

    s_vehicleState.tx_period_ms = clamp_u16( period_ms, CAN_TX_PERIOD_MIN_MS, CAN_TX_PERIOD_MAX_MS );
    s_vehicleState.last_rx_tick = rx_tick;

    (void)xSemaphoreGive( g_stateMutex );
    return true;
}

bool VehicleState_ApplySimOverride( uint8_t field_id, uint16_t value, uint32_t rx_tick )
{
    bool ok = true;

    if( ( g_stateMutex == NULL ) ||
        ( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) != pdTRUE ) )
    {
        return false;
    }

    switch( field_id )
    {
        case ( uint8_t ) SIM_FIELD_BATTERY_X10:
            s_vehicleState.battery_x10 = ( uint8_t ) clamp_u16( value, BATTERY_X10_MIN, BATTERY_X10_MAX );
            s_vehicleState.override_mask |= OVR_BIT_BATTERY;
            break;

        case ( uint8_t ) SIM_FIELD_TPMS_FL_X2:
            s_vehicleState.tpms_fl_x2 = ( uint8_t ) clamp_u16( value, TPMS_X2_MIN, TPMS_X2_MAX );
            s_vehicleState.override_mask |= OVR_BIT_TPMS_FL;
            break;

        case ( uint8_t ) SIM_FIELD_TPMS_FR_X2:
            s_vehicleState.tpms_fr_x2 = ( uint8_t ) clamp_u16( value, TPMS_X2_MIN, TPMS_X2_MAX );
            s_vehicleState.override_mask |= OVR_BIT_TPMS_FR;
            break;

        case ( uint8_t ) SIM_FIELD_TPMS_RL_X2:
            s_vehicleState.tpms_rl_x2 = ( uint8_t ) clamp_u16( value, TPMS_X2_MIN, TPMS_X2_MAX );
            s_vehicleState.override_mask |= OVR_BIT_TPMS_RL;
            break;

        case ( uint8_t ) SIM_FIELD_TPMS_RR_X2:
            s_vehicleState.tpms_rr_x2 = ( uint8_t ) clamp_u16( value, TPMS_X2_MIN, TPMS_X2_MAX );
            s_vehicleState.override_mask |= OVR_BIT_TPMS_RR;
            break;

        case ( uint8_t ) SIM_FIELD_SPEED_X10:
            s_vehicleState.speed_x10 = clamp_u16( value, SPEED_X10_MIN, SPEED_X10_MAX );
            s_vehicleState.override_mask |= OVR_BIT_SPEED;
            break;

        case ( uint8_t ) SIM_FIELD_RPM:
            s_vehicleState.rpm = clamp_u16( value, RPM_MIN, RPM_MAX );
            s_vehicleState.override_mask |= OVR_BIT_RPM;
            break;

        case ( uint8_t ) SIM_FIELD_COOLANT_C:
        {
            int16_t temp_c = ( int16_t ) value;
            if( temp_c < COOLANT_TEMP_MIN_C ) { temp_c = COOLANT_TEMP_MIN_C; }
            if( temp_c > COOLANT_TEMP_MAX_C ) { temp_c = COOLANT_TEMP_MAX_C; }
            s_vehicleState.coolant_temp_c = temp_c;
            s_vehicleState.override_mask |= OVR_BIT_COOLANT;
            break;
        }

        case ( uint8_t ) SIM_FIELD_FUEL_PCT:
            s_vehicleState.fuel_pct = ( uint8_t ) clamp_u16( value, FUEL_PCT_MIN, FUEL_PCT_MAX );
            s_vehicleState.override_mask |= OVR_BIT_FUEL;
            break;

        case ( uint8_t ) SIM_FIELD_CLEAR_ALL:
            s_vehicleState.override_mask = 0U;
            s_vehicleState.battery_x10   = BATTERY_X10_DEFAULT;
            s_vehicleState.tpms_fl_x2    = TPMS_FL_X2_DEFAULT;
            s_vehicleState.tpms_fr_x2    = TPMS_FR_X2_DEFAULT;
            s_vehicleState.tpms_rl_x2    = TPMS_RL_X2_DEFAULT;
            s_vehicleState.tpms_rr_x2    = TPMS_RR_X2_DEFAULT;
            break;

        default:
            ok = false;
            break;
    }

    if( ok )
    {
        s_vehicleState.last_rx_tick = rx_tick;
    }

    (void)xSemaphoreGive( g_stateMutex );
    return ok;
}

bool VehicleState_RecordPing( uint32_t rx_tick )
{
    if( ( g_stateMutex == NULL ) ||
        ( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) != pdTRUE ) )
    {
        return false;
    }

    s_vehicleState.last_rx_tick = rx_tick;
    (void)xSemaphoreGive( g_stateMutex );
    return true;
}

void VehicleState_SetCanBusFault( bool fault )
{
    if( ( g_stateMutex != NULL ) &&
        ( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) == pdTRUE ) )
    {
        s_vehicleState.can_bus_fault = fault;
        (void)xSemaphoreGive( g_stateMutex );
    }
}

bool VehicleState_GetCanBusFault( void )
{
    bool fault = false;

    if( ( g_stateMutex != NULL ) &&
        ( xSemaphoreTake( g_stateMutex, pdMS_TO_TICKS( STATE_MUTEX_TIMEOUT_MS ) ) == pdTRUE ) )
    {
        fault = s_vehicleState.can_bus_fault;
        (void)xSemaphoreGive( g_stateMutex );
    }
    return fault;
}
