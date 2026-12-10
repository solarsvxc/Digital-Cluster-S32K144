#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * Arduino Mega 2560 + MCP2515 Digital Cluster ECU Configuration
 * ============================================================================ */

/* MCP2515 Crystal Frequency: set to 8 (most common blue module) or 16 (MHz) */
#ifndef MCP2515_CLOCK_MHZ
#define MCP2515_CLOCK_MHZ           8U
#endif

/* Hardware SPI Pins on Arduino Mega 2560: MISO=50, MOSI=51, SCK=52, SS=53 */
#define PIN_MCP2515_CS              53U
#define PIN_MCP2515_INT             2U

/* 4 Analog Potentiometer Inputs (10-bit ADC 0..1023) */
#define PIN_ADC_SPEED               A0
#define PIN_ADC_RPM                 A1
#define PIN_ADC_COOLANT             A2
#define PIN_ADC_FUEL                A3

/* 2 Push Buttons (Active-Low with internal INPUT_PULLUP) */
#define PIN_BTN_GEAR_NEXT           22U
#define PIN_BTN_ALERT_ACK           23U

/* 6 Digital Telltale Switches (Active-Low with internal INPUT_PULLUP) */
#define PIN_SW_TURN_LEFT            24U
#define PIN_SW_TURN_RIGHT           25U
#define PIN_SW_HAZARD               26U
#define PIN_SW_PARKING_BRAKE        27U
#define PIN_SW_SEAT_BELT            28U
#define PIN_SW_DOOR                 29U

/* Local Indicator LEDs & Buzzer (Active-High) */
#define PIN_LED_HEARTBEAT           13U   /* Mega 2560 onboard LED */
#define PIN_LED_ALERT_RED           30U
#define PIN_LED_CAN_BLUE            31U
#define PIN_BUZZER_OUT              32U

/* Output logic levels (Active-High for standard Arduino LEDs & active buzzer) */
#define LED_ACTIVE_ON               1U
#define LED_ACTIVE_OFF              0U
#define BUZZER_ACTIVE_ON            1U
#define BUZZER_ACTIVE_OFF           0U

/* ============================================================================
 * CAN Classic 2.0A Protocol IDs & Timing (500 kbps, 100% compatible w/ Qt HMI)
 * ============================================================================ */
#define CAN_ID_POWERTRAIN           0x100UL
#define CAN_ID_TELLTALES            0x101UL
#define CAN_ID_TPMS                 0x102UL
#define CAN_ID_HMI_CMD              0x200UL

#define CAN_TX_PERIOD_DEFAULT_MS    50U
#define CAN_TX_PERIOD_MIN_MS        20U
#define CAN_TX_PERIOD_MAX_MS        1000U
#define CAN_TPMS_PERIOD_MS          200U

/* Cooperative Scheduler Periods */
#define PERIOD_DIGITAL_MS           10U
#define PERIOD_ANALOG_MS            20U
#define PERIOD_ALERT_MS             20U
#define PERIOD_HEARTBEAT_HALF_MS    500U
#define DIGITAL_DEBOUNCE_TICKS      3U    /* 3 x 10 ms = 30 ms */

/* ============================================================================
 * Signal Scaling & Default Values
 * ============================================================================ */
#define ADC_MAX_COUNTS              1023U
#define SPEED_MAX_X10               2400U  /* 240.0 km/h */
#define RPM_MAX                     8000U
#define COOLANT_MIN_C               50
#define COOLANT_MAX_C               130
#define FUEL_MAX_PCT                100U

#define DEFAULT_COOLANT_C           88
#define DEFAULT_FUEL_PCT            72U
#define DEFAULT_BATTERY_X10         138U   /* 13.8 V */
#define DEFAULT_TPMS_FRONT_X2       66U    /* 33.0 PSI */
#define DEFAULT_TPMS_REAR_X2        64U    /* 32.0 PSI */

/* ============================================================================
 * Local P1 Safety Alert Thresholds & Bitmask (Matches alertEngine.ts / QML)
 * ============================================================================ */
#define P1_COOLANT_OVERHEAT_C       115
#define P1_TPMS_CRIT_LOW_X2         44U    /* < 22.0 PSI */
#define P1_TPMS_CRIT_HIGH_X2        90U    /* > 45.0 PSI */
#define P1_TPMS_WARN_LOW_X2         54U    /* < 27.0 PSI */
#define P1_TPMS_WARN_HIGH_X2        82U    /* > 41.0 PSI */
#define P1_FUEL_CRIT_MAX_PCT        5U     /* <= 5 % */
#define P1_SEATBELT_MIN_SPEED_X10   150U   /* >= 15.0 km/h */
#define P1_BATTERY_CRIT_LOW_X10     115U   /* < 11.5 V */
#define P1_BATTERY_CRIT_HIGH_X10    150U   /* > 15.0 V */

#define P1_BIT_OVERHEAT             ( 1U << 0U )
#define P1_BIT_EPB_DRIVING          ( 1U << 1U )
#define P1_BIT_DOOR_DRIVING         ( 1U << 2U )
#define P1_BIT_TPMS_CRIT            ( 1U << 3U )
#define P1_BIT_FUEL_CRIT            ( 1U << 4U )
#define P1_BIT_SEATBELT_CRIT        ( 1U << 5U )
#define P1_BIT_BATTERY_CRIT         ( 1U << 6U )
#define P1_ALL_MASK                 0x7FU

/* Buzzer & Alert LED Timing */
#define BUZZER_BEEP_ON_MS           200U
#define BUZZER_BEEP_PERIOD_MS       500U
#define LED_BLINK_4HZ_HALF_MS       125U

#endif /* APP_CONFIG_H */
