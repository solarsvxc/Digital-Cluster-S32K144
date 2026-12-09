#include "FreeRTOS.h"
#include "task.h"

#include "Clock_Ip.h"
#include "OsIf.h"
#include "Port_Ci_Port_Ip.h"
#include "Gpio_Dio_Ip.h"
#include "IntCtrl_Ip.h"
#include "Adc_Ip.h"
#include "FlexCAN_Ip.h"
#include "Wdog_Ip.h"

#include "app_config.h"
#include "vehicle_state.h"
#include "tasks/app_tasks.h"

void App_WritePinAtomic( void * const gpio_base, uint32_t pin, uint8_t level )
{
    taskENTER_CRITICAL();
    Gpio_Dio_Ip_WritePin( ( GPIO_Type * ) gpio_base,
                          ( Gpio_Dio_Ip_PinsChannelType ) pin,
                          ( Gpio_Dio_Ip_PinsLevelType ) level );
    taskEXIT_CRITICAL();
}

static void enter_safe_fault_halt( void )
{
    portDISABLE_INTERRUPTS();

    /* Safe actuator state: Red Fault LED ON, Buzzer OFF, Status LEDs OFF */
    Gpio_Dio_Ip_WritePin( IP_PTD, LED_RED_ALERT_PIN, LED_ACTIVE_ON );
    Gpio_Dio_Ip_WritePin( IP_PTD, LED_GREEN_HB_PIN,  LED_ACTIVE_OFF );
    Gpio_Dio_Ip_WritePin( IP_PTD, LED_BLUE_CAN_PIN,  LED_ACTIVE_OFF );
    Gpio_Dio_Ip_WritePin( IP_PTE, BUZZER_OUT_PIN,    BUZZER_ACTIVE_OFF );

    for( ;; )
    {
    }
}

void App_AssertCalled( const char *file, int line )
{
    (void)file;
    (void)line;
    enter_safe_fault_halt();
}

void vApplicationStackOverflowHook( TaskHandle_t xTask, char *pcTaskName )
{
    (void)xTask;
    (void)pcTaskName;
    enter_safe_fault_halt();
}

void vApplicationMallocFailedHook( void )
{
    enter_safe_fault_halt();
}

bool App_CreateAllTasks( void )
{
    bool ok = true;

    ok = ok && ( xTaskCreate( SupervisorTask, "Supervisor", STACK_SUPERVISOR_WORDS,
                              NULL, PRIO_SUPERVISOR_TASK, NULL ) == pdPASS );

    ok = ok && ( xTaskCreate( DigitalInTask,  "DigitalIn",  STACK_DIGITAL_IN_WORDS,
                              NULL, PRIO_DIGITAL_IN_TASK, NULL ) == pdPASS );

    ok = ok && ( xTaskCreate( AnalogInTask,   "AnalogIn",   STACK_ANALOG_IN_WORDS,
                              NULL, PRIO_ANALOG_IN_TASK, &g_analogTaskHandle ) == pdPASS );

    ok = ok && ( xTaskCreate( CanRxTask,      "CanRx",      STACK_CAN_RX_WORDS,
                              NULL, PRIO_CAN_RX_TASK, NULL ) == pdPASS );

    ok = ok && ( xTaskCreate( AlertTask,      "Alert",      STACK_ALERT_WORDS,
                              NULL, PRIO_ALERT_TASK, NULL ) == pdPASS );

    ok = ok && ( xTaskCreate( CanTxTask,      "CanTx",      STACK_CAN_TX_WORDS,
                              NULL, PRIO_CAN_TX_TASK, &g_canTxTaskHandle ) == pdPASS );

    ok = ok && ( xTaskCreate( StatusLedTask,  "StatusLed",  STACK_STATUS_LED_WORDS,
                              NULL, PRIO_STATUS_LED_TASK, NULL ) == pdPASS );

    return ok;
}

void App_BootInitBeforeScheduler( void )
{
    Clock_Ip_StatusType clk_status;
    Adc_Ip_StatusType   adc_cal_status;

    /* 1. System Clocks: SOSC 8 MHz -> SPLL 160 MHz -> CORE 80 MHz / BUS 40 MHz, LPO 128 kHz */
    clk_status = Clock_Ip_Init( APP_CLOCK_CFG_PTR );
    configASSERT( clk_status == CLOCK_IP_SUCCESS );

    /* 1b. Initialize RTD OSIF counter after CORE_CLK is at 80 MHz before any RTD _Ip timeout */
    OsIf_Init( NULL );

    /* 2. Port Muxing & Internal Pull-ups (avoids SWD & UJA1169 LPSPI1 pins) */
    (void)Port_Ci_Port_Ip_Init( APP_PIN_COUNT, APP_PIN_MUX_CFG_ARR );

    /* Safe OFF levels before any task or interrupt runs */
    App_WritePinAtomic( IP_PTD, LED_RED_ALERT_PIN, LED_ACTIVE_OFF );
    App_WritePinAtomic( IP_PTD, LED_GREEN_HB_PIN,  LED_ACTIVE_OFF );
    App_WritePinAtomic( IP_PTD, LED_BLUE_CAN_PIN,  LED_ACTIVE_OFF );
    App_WritePinAtomic( IP_PTE, BUZZER_OUT_PIN,    BUZZER_ACTIVE_OFF );

    /* 3. Peripheral hardware init (IRQs not yet enabled in NVIC) */
    Adc_Ip_Init( APP_ADC_INSTANCE, APP_ADC0_CFG_PTR );
    adc_cal_status = Adc_Ip_DoCalibration( APP_ADC_INSTANCE );
    configASSERT( adc_cal_status == ADC_IP_STATUS_SUCCESS );

    (void)FlexCAN_Ip_Init( APP_CAN_INSTANCE, APP_FLEXCAN0_STATE_PTR, APP_FLEXCAN0_CFG_PTR );

    /* 4. Create RTOS IPC primitives & all 7 tasks BEFORE enabling peripheral IRQs */
    configASSERT( VehicleState_Init() );
    configASSERT( App_CreateAllTasks() );

    /* 5. Mask FreeRTOS-aware IRQ priorities until vTaskStartScheduler() resets BASEPRI via SVC */
    portDISABLE_INTERRUPTS();

    /* 6. Enable NVIC IRQs (priority 6 >= 5), arm FlexCAN0 MB3 RX, and start 2000 ms WDOG */
    (void)IntCtrl_Ip_Init( APP_INTCTRL_CFG_PTR );
    CanApp_InitMailboxes();
    (void)Wdog_Ip_Init( APP_WDOG_INSTANCE, APP_WDOG0_CFG_PTR );
}

#ifndef UNIT_TEST
int main( void )
{
    App_BootInitBeforeScheduler();
    vTaskStartScheduler();

    /* Should never reach here if heap_4 (12 KB) accommodated Idle Task */
    enter_safe_fault_halt();
    return 0;
}
#endif
