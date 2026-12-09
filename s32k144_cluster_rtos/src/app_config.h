#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>
#include <stdbool.h>

/*===========================================================================
 * 1. S32K144EVB-Q100 Pin Mapping (Hybrid Hardware Configuration)
 *    Reserved/untouched pins:
 *      - SWD/JTAG: PTA4, PTC4, PTC5, PTA10
 *      - SBC UJA1169 (LPSPI1): PTB14, PTB15, PTB16, PTB17
 *===========================================================================*/

/* EVB Pushbuttons (External pull-down on EVB -> Active-High: 1 = pressed) */
#define BTN_GEAR_NEXT_PIN           ( 12U ) /* PTC12 - SW2: cycle P->R->N->D */
#define BTN_ALERT_ACK_PIN           ( 13U ) /* PTC13 - SW3: local P1 ACK     */
#define BTN_EVB_ACTIVE_LEVEL        ( 1U )

/* External Switches on J1 Header (Internal pull-up -> Active-Low: 0 = ON) */
#define SW_TURN_LEFT_PIN            ( 8U )  /* PTB8  - J1-05 */
#define SW_TURN_RIGHT_PIN           ( 9U )  /* PTB9  - J1-07 */
#define SW_HAZARD_PIN               ( 10U ) /* PTB10 - J1-09 */
#define SW_PARKING_BRAKE_PIN        ( 11U ) /* PTB11 - J1-11 */
#define SW_SEATBELT_PIN             ( 5U )  /* PTD5  - J1-12 (0 = unbuckled) */
#define SW_DOOR_OPEN_PIN            ( 3U )  /* PTD3  - J1-14 (0 = door open) */
#define SW_EXT_ACTIVE_LEVEL         ( 0U )

/* EVB RGB LEDs (Active-Low: 0 = ON, 1 = OFF) */
#define LED_BLUE_CAN_PIN            ( 0U )  /* PTD0  - Owned by StatusLedTask */
#define LED_RED_ALERT_PIN           ( 15U ) /* PTD15 - Owned by AlertTask     */
#define LED_GREEN_HB_PIN            ( 16U ) /* PTD16 - Owned by StatusLedTask */
#define LED_ACTIVE_ON               ( 0U )
#define LED_ACTIVE_OFF              ( 1U )

/* External Buzzer on J3-06 (Active-High: 1 = ON, 0 = OFF) */
#define BUZZER_OUT_PIN              ( 0U )  /* PTE0  - Owned by AlertTask     */
#define BUZZER_ACTIVE_ON            ( 1U )
#define BUZZER_ACTIVE_OFF           ( 0U )

/* Digital Input Debounce */
#define DIGITAL_SCAN_PERIOD_MS      ( 10U )
#define DIGITAL_DEBOUNCE_SAMPLES    ( 3U )  /* 3 x 10 ms = 30 ms stable       */

/*===========================================================================
 * 2. ADC0 Channels & Signal Scaling (12-bit: 0..4095)
 *===========================================================================*/
#define APP_ADC_INSTANCE            ( 0U )
#define APP_ADC_NUM_CHANNELS        ( 4U )
#define APP_ADC_RAW_MAX             ( 4095U )
#define APP_ADC_CONV_TIMEOUT_MS     ( 10U )
#define ANALOG_SCAN_PERIOD_MS       ( 20U )

/* Logical index in AnalogInTask scan table */
#define ANALOG_CH_SPEED_IDX         ( 0U )  /* PTC14 - ADC0_SE12 (EVB RV1)    */
#define ANALOG_CH_RPM_IDX           ( 1U )  /* PTB0  - ADC0_SE4  (J4-05)      */
#define ANALOG_CH_COOLANT_IDX       ( 2U )  /* PTB1  - ADC0_SE5  (J4-07)      */
#define ANALOG_CH_FUEL_IDX          ( 3U )  /* PTA6  - ADC0_SE2  (J4-09)      */

/* Physical Engineering Ranges (Integer Fixed-Point) */
#define SPEED_X10_MIN               ( 0U )
#define SPEED_X10_MAX               ( 2400U )   /* 240.0 km/h */
#define RPM_MIN                     ( 0U )
#define RPM_MAX                     ( 8000U )   /* 8000 RPM   */
#define COOLANT_TEMP_MIN_C          ( 50 )      /* 50 degC    */
#define COOLANT_TEMP_MAX_C          ( 130 )     /* 130 degC   */
#define COOLANT_CAN_OFFSET          ( 40 )      /* CAN byte = degC + 40 */
#define FUEL_PCT_MIN                ( 0U )
#define FUEL_PCT_MAX                ( 100U )    /* 100 %      */

/* Default Hybrid Values (Overridable via CAN 0x200 CMD_SET_SIM) */
#define BATTERY_X10_MIN             ( 100U )    /* 10.0 V     */
#define BATTERY_X10_MAX             ( 155U )    /* 15.5 V     */
#define BATTERY_X10_DEFAULT         ( 138U )    /* 13.8 V     */

#define TPMS_X2_MIN                 ( 0U )      /* 0.0 PSI    */
#define TPMS_X2_MAX                 ( 100U )    /* 50.0 PSI   */
#define TPMS_FL_X2_DEFAULT          ( 66U )     /* 33.0 PSI   */
#define TPMS_FR_X2_DEFAULT          ( 66U )     /* 33.0 PSI   */
#define TPMS_RL_X2_DEFAULT          ( 64U )     /* 32.0 PSI   */
#define TPMS_RR_X2_DEFAULT          ( 64U )     /* 32.0 PSI   */

/*===========================================================================
 * 3. Local P1 Critical Thresholds (100% synced with TelemetryStore.qml)
 *===========================================================================*/
#define P1_COOLANT_OVERHEAT_C       ( 115 )     /* >= 115 degC               */
#define P1_FUEL_CRIT_MAX_PCT        ( 7U )      /* <= 7 %                    */
#define P1_SEATBELT_MIN_SPEED_X10   ( 150U )    /* >= 15.0 km/h              */
#define P1_TPMS_CRIT_LOW_X2         ( 52U )     /* < 26.0 PSI (52 * 0.5)     */
#define P1_TPMS_CRIT_HIGH_X2        ( 80U )     /* > 40.0 PSI (80 * 0.5)     */
#define P1_TPMS_WARN_LOW_X2         ( 60U )     /* < 30.0 PSI (60 * 0.5)     */
#define P1_TPMS_WARN_HIGH_X2        ( 72U )     /* > 36.0 PSI (72 * 0.5)     */
#define P1_BATTERY_CRIT_LOW_X10     ( 115U )    /* < 11.5 V                  */
#define P1_BATTERY_CRIT_HIGH_X10    ( 152U )    /* > 15.2 V                  */

/* Alert Timing (AlertTask period = 50 ms) */
#define ALERT_TASK_PERIOD_MS        ( 50U )
#define BUZZER_BEEP_PERIOD_MS       ( 500U )
#define BUZZER_BEEP_ON_MS           ( 200U )    /* 200 ms ON / 300 ms OFF    */
#define LED_BLINK_4HZ_HALF_MS       ( 125U )    /* ~4 Hz toggle (100..150ms) */
#define LED_BLINK_1HZ_HALF_MS       ( 500U )    /* 1 Hz toggle (500ms/500ms) */

/*===========================================================================
 * 4. CAN Classic 2.0A Protocol & FlexCAN0 Configuration (500 kbps)
 *===========================================================================*/
#define APP_CAN_INSTANCE            ( 0U )
#define CAN_FRAME_DLC               ( 8U )

/* CAN Standard 11-bit Arbitration IDs */
#define CAN_ID_POWERTRAIN_STATUS    ( 0x100UL ) /* TX MB0 */
#define CAN_ID_BODY_TELLTALES       ( 0x101UL ) /* TX MB1 */
#define CAN_ID_TPMS_PRESSURE        ( 0x102UL ) /* TX MB2 */
#define CAN_ID_CLUSTER_CMD          ( 0x200UL ) /* RX MB3 */

/* Dedicated FlexCAN0 Message Buffer Indices */
#define CAN_MB_TX_POWERTRAIN        ( 0U )
#define CAN_MB_TX_TELLTALES         ( 1U )
#define CAN_MB_TX_TPMS              ( 2U )
#define CAN_MB_RX_CLUSTER_CMD       ( 3U )
#define CAN_TX_MB_COUNT             ( 3U )

/* CAN Timing & Queue Limits */
#define CAN_RX_QUEUE_LENGTH         ( 8U )
#define CAN_RX_WAIT_TIMEOUT_MS      ( 200U )
#define CAN_TX_PERIOD_DEFAULT_MS    ( 50U )
#define CAN_TX_PERIOD_MIN_MS        ( 20U )
#define CAN_TX_PERIOD_MAX_MS        ( 1000U )
#define CAN_TX_TPMS_PERIOD_MS       ( 200U )
#define CAN_MB_BUSY_TIMEOUT_MS      ( 20U )
#define CAN_RX_ACTIVITY_LED_MS      ( 200U )

/*===========================================================================
 * 5. FreeRTOS Task Priorities, Stack Sizes (in 32-bit words), & WDOG
 *===========================================================================*/
#define PRIO_SUPERVISOR_TASK        ( 5U )
#define PRIO_DIGITAL_IN_TASK        ( 4U )
#define PRIO_ANALOG_IN_TASK         ( 4U )
#define PRIO_CAN_RX_TASK            ( 3U )
#define PRIO_ALERT_TASK             ( 3U )
#define PRIO_CAN_TX_TASK            ( 2U )
#define PRIO_STATUS_LED_TASK        ( 1U )

#define STACK_SUPERVISOR_WORDS      ( 160U )    /* 640 B */
#define STACK_DIGITAL_IN_WORDS      ( 160U )    /* 640 B */
#define STACK_ANALOG_IN_WORDS       ( 192U )    /* 768 B */
#define STACK_CAN_RX_WORDS          ( 224U )    /* 896 B */
#define STACK_ALERT_WORDS           ( 192U )    /* 768 B */
#define STACK_CAN_TX_WORDS          ( 224U )    /* 896 B */
#define STACK_STATUS_LED_WORDS      ( 128U )    /* 512 B */

/* Mutex Lock Timeout */
#define STATE_MUTEX_TIMEOUT_MS      ( 10U )

/* Hardware Watchdog & Supervisor Timing */
#define APP_WDOG_INSTANCE           ( 0U )
#define SUPERVISOR_PERIOD_MS        ( 500U )
#define STATUS_LED_PERIOD_MS        ( 50U )
#define WDOG_WORKER_COUNT           ( 6U )
#define WDOG_MAX_MISS_COUNT         ( 2U )      /* 3 x 500 ms = 1500 ms < 2000 ms WDOG */

/* Watchdog Event Group Bits (g_wdogEvents) */
#define WDOG_BIT_DIGITAL_IN         ( 1UL << 0U )
#define WDOG_BIT_ANALOG_IN          ( 1UL << 1U )
#define WDOG_BIT_CAN_RX             ( 1UL << 2U )
#define WDOG_BIT_ALERT              ( 1UL << 3U )
#define WDOG_BIT_CAN_TX             ( 1UL << 4U )
#define WDOG_BIT_STATUS_LED         ( 1UL << 5U )
#define WDOG_ALL_WORKER_BITS        ( 0x3FUL )

/* Alert Event Group Bits (g_alertEvents) */
#define EVT_ALERT_EVALUATE          ( 1UL << 0U )
#define EVT_ACK_BTN                 ( 1UL << 1U )
#define EVT_ACK_CAN                 ( 1UL << 2U )
#define EVT_ALERT_ALL_BITS          ( EVT_ALERT_EVALUATE | EVT_ACK_BTN | EVT_ACK_CAN )

/* CanTxTask Notification Bits */
#define NOTIFY_TX_IMMEDIATE_0X101   ( 1UL << 0U )

/*===========================================================================
 * 6. S32 Configuration Tools Generated Symbol Aliases
 *    Adjust here if your S32CT project uses Variant suffixes (e.g. _VS_0).
 *===========================================================================*/
#define APP_CLOCK_CFG_PTR           ( &Clock_Ip_aClockConfig[0] )
#define APP_PIN_COUNT               ( NUM_OF_CONFIGURED_PINS0 )
#define APP_PIN_MUX_CFG_ARR         ( g_pin_mux_InitConfigArr0 )
#define APP_INTCTRL_CFG_PTR         ( &IntCtrlConfig_0 )
#define APP_ADC0_CFG_PTR            ( &AdcHwUnit_0 )
#define APP_FLEXCAN0_STATE_PTR      ( &FlexCAN_State0 )
#define APP_FLEXCAN0_CFG_PTR        ( &FlexCAN_Config0 )
#define APP_WDOG0_CFG_PTR           ( &Wdog_Ip_Cfg0 )

#endif /* APP_CONFIG_H */
