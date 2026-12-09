#include "tasks/app_tasks.h"
#include "Gpio_Dio_Ip.h"
#include "Wdog_Ip.h"
#include <string.h>

bool Supervisor_StepWatchdog( uint32_t checkin_bits,
                              uint8_t  miss_cnt[WDOG_WORKER_COUNT] )
{
    uint8_t i;
    bool    all_healthy = true;

    if( miss_cnt == NULL )
    {
        return false;
    }

    for( i = 0U; i < WDOG_WORKER_COUNT; i++ )
    {
        if( ( checkin_bits & ( 1UL << i ) ) != 0UL )
        {
            miss_cnt[i] = 0U;
        }
        else
        {
            if( miss_cnt[i] < 255U )
            {
                miss_cnt[i]++;
            }
        }

        if( miss_cnt[i] > WDOG_MAX_MISS_COUNT )
        {
            all_healthy = false;
        }
    }

    return all_healthy;
}

/*---------------------------------------------------------------------------
 * SupervisorTask (Priority 5, 500 ms periodic)
 * Services Hardware Watchdog (2000 ms timeout) ONLY if every worker task has
 * checked in within <= 2 missed windows (max 1500 ms < 2000 ms WDOG).
 *---------------------------------------------------------------------------*/
void SupervisorTask( void *pvParameters )
{
    uint8_t    miss_cnt[WDOG_WORKER_COUNT];
    TickType_t last_wake_tick;

    (void)pvParameters;
    memset( miss_cnt, 0, sizeof( miss_cnt ) );
    last_wake_tick = xTaskGetTickCount();

    for( ;; )
    {
        vTaskDelayUntil( &last_wake_tick, pdMS_TO_TICKS( SUPERVISOR_PERIOD_MS ) );

        if( g_wdogEvents != NULL )
        {
            EventBits_t bits = xEventGroupClearBits( g_wdogEvents, WDOG_ALL_WORKER_BITS );

            if( Supervisor_StepWatchdog( ( uint32_t ) bits, miss_cnt ) )
            {
                Wdog_Ip_Service( APP_WDOG_INSTANCE );
            }
        }
    }
}

uint8_t StatusLed_ComputeBlueLevel( bool    bus_fault,
                                    bool    has_recent_activity,
                                    uint8_t tick_50ms_cnt )
{
    if( bus_fault )
    {
        /* 4 Hz fast blink (2 ticks ON / 3 ticks OFF = 250 ms period) */
        return ( ( tick_50ms_cnt % 5U ) < 2U ) ? LED_ACTIVE_ON : LED_ACTIVE_OFF;
    }
    if( has_recent_activity )
    {
        /* Solid ON during healthy CAN traffic (distinct from 4 Hz fault blink) */
        return LED_ACTIVE_ON;
    }
    return LED_ACTIVE_OFF;
}

/*---------------------------------------------------------------------------
 * StatusLedTask (Priority 1, 50 ms periodic)
 * Exclusive hardware owner of:
 *   - PTD16 (Green LED, active-low): 1 Hz OS Heartbeat (500 ms ON / 500 ms OFF)
 *   - PTD0  (Blue LED, active-low) : 4 Hz blink on CAN fault, solid ON on
 *                                    active CAN traffic, OFF when bus idle
 *---------------------------------------------------------------------------*/
void StatusLedTask( void *pvParameters )
{
    TickType_t last_wake_tick;
    uint8_t    tick_50ms_cnt = 0U;

    (void)pvParameters;
    App_WritePinAtomic( IP_PTD, LED_GREEN_HB_PIN, LED_ACTIVE_OFF );
    App_WritePinAtomic( IP_PTD, LED_BLUE_CAN_PIN, LED_ACTIVE_OFF );

    last_wake_tick = xTaskGetTickCount();

    for( ;; )
    {
        uint8_t green_level;
        uint8_t blue_level;

        /* 1 Hz Green Heartbeat: 10 ticks ON (500 ms) / 10 ticks OFF (500 ms) */
        green_level = ( ( tick_50ms_cnt % 20U ) < 10U ) ? LED_ACTIVE_ON : LED_ACTIVE_OFF;
        App_WritePinAtomic( IP_PTD, LED_GREEN_HB_PIN, green_level );

        /* Blue CAN Status LED */
        blue_level = StatusLed_ComputeBlueLevel( VehicleState_GetCanBusFault(),
                                                 CanApp_HasRecentActivity(),
                                                 tick_50ms_cnt );
        App_WritePinAtomic( IP_PTD, LED_BLUE_CAN_PIN, blue_level );

        tick_50ms_cnt++;
        if( tick_50ms_cnt >= 200U )
        {
            tick_50ms_cnt = 0U;
        }

        if( g_wdogEvents != NULL )
        {
            (void)xEventGroupSetBits( g_wdogEvents, WDOG_BIT_STATUS_LED );
        }

        vTaskDelayUntil( &last_wake_tick, pdMS_TO_TICKS( STATUS_LED_PERIOD_MS ) );
    }
}
