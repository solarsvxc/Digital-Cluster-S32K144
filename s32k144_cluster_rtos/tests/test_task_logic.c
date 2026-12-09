#include <stdio.h>
#include <string.h>
#include "tasks/app_tasks.h"
#include "alert_logic.h"
#include "FlexCAN_Ip.h"
#include "Gpio_Dio_Ip.h"
#include "OsIf.h"

static int g_failures = 0;

#define EXPECT_EQ(actual, expected, msg) do { \
    long long _a = (long long)(actual); \
    long long _e = (long long)(expected); \
    if (_a != _e) { \
        printf("FAIL: %s (line %d): expected %lld, got %lld\n", (msg), __LINE__, _e, _a); \
        g_failures++; \
    } \
} while (0)

#define EXPECT_TRUE(cond, msg) do { \
    if (!(cond)) { \
        printf("FAIL: %s (line %d): condition false\n", (msg), __LINE__); \
        g_failures++; \
    } \
} while (0)

static void test_debounce_3_samples_gear_cycle_and_ack(void)
{
    DigitalDebounceState_t st;
    DigitalStepEvents_t ev;
    uint8_t base = (1U << DIG_CH_EPB); /* EPB active on boot */
    memset(&st, 0, sizeof(st));

    /* First sample seeds initial switch state without false button press */
    Digital_StepDebounce(&st, base, &ev);
    EXPECT_EQ(st.gear, GEAR_POS_P, "initial gear P");
    EXPECT_EQ(st.stable_mask, base, "initial EPB seeded");

    /* 2 samples of SW2 bounce (< 30 ms) must NOT change gear */
    Digital_StepDebounce(&st, base | (1U << DIG_CH_BTN_GEAR), &ev);
    Digital_StepDebounce(&st, base | (1U << DIG_CH_BTN_GEAR), &ev);
    EXPECT_EQ(st.gear, GEAR_POS_P, "2 samples bounce ignored");
    Digital_StepDebounce(&st, base, &ev); /* bounce drops */

    /* 3 consecutive samples of SW2 (30 ms) -> gear P -> R and notifies CanTx */
    Digital_StepDebounce(&st, base | (1U << DIG_CH_BTN_GEAR), &ev);
    Digital_StepDebounce(&st, base | (1U << DIG_CH_BTN_GEAR), &ev);
    Digital_StepDebounce(&st, base | (1U << DIG_CH_BTN_GEAR), &ev);
    EXPECT_EQ(st.gear, GEAR_POS_R, "3 samples SW2 cycles P -> R");
    EXPECT_TRUE(ev.gear_or_switch_changed, "gear change sets immediate TX flag");

    /* Holding SW2 longer does NOT keep cycling gear */
    Digital_StepDebounce(&st, base | (1U << DIG_CH_BTN_GEAR), &ev);
    EXPECT_EQ(st.gear, GEAR_POS_R, "holding SW2 does not double-step");

    /* Release SW2 (3 samples), then cycle R -> N -> D -> P */
    for (int cycle = 0; cycle < 3; cycle++) {
        for (int i = 0; i < 3; i++) Digital_StepDebounce(&st, base, &ev);
        for (int i = 0; i < 3; i++) Digital_StepDebounce(&st, base | (1U << DIG_CH_BTN_GEAR), &ev);
    }
    EXPECT_EQ(st.gear, GEAR_POS_P, "full cycle P->R->N->D->P wraps cleanly");

    /* SW3 ACK rising edge after 3 samples */
    for (int i = 0; i < 3; i++) Digital_StepDebounce(&st, base, &ev);
    Digital_StepDebounce(&st, base | (1U << DIG_CH_BTN_ACK), &ev);
    Digital_StepDebounce(&st, base | (1U << DIG_CH_BTN_ACK), &ev);
    EXPECT_TRUE(!ev.ack_btn_pressed, "SW3 < 30ms not triggered");
    Digital_StepDebounce(&st, base | (1U << DIG_CH_BTN_ACK), &ev);
    EXPECT_TRUE(ev.ack_btn_pressed, "SW3 30ms triggers ACK");
}

static void test_iir_filter_q4_and_integer_scaling(void)
{
    AnalogFilterState_t fst;
    uint16_t raw_arr[APP_ADC_NUM_CHANNELS];
    uint16_t speed_x10, rpm;
    int16_t  coolant_c;
    uint8_t  fuel_pct;
    memset(&fst, 0, sizeof(fst));

    /* First sample seeds exact value (no slow startup lag) */
    EXPECT_EQ(Analog_FilterStepIirQ4(&fst, 0U, 2000U), 2000U, "first sample seeds exact 2000");

    /* Step input from 2000 to 4000 with alpha=0.25 -> 2000 + 0.25*(2000) = 2500 */
    EXPECT_EQ(Analog_FilterStepIirQ4(&fst, 0U, 4000U), 2500U, "alpha=0.25 step 2000->4000 = 2500");

    /* Converges all the way to full-scale 4095 and 0 without integer deadband */
    uint16_t v = 0U;
    for (int i = 0; i < 40; i++) v = Analog_FilterStepIirQ4(&fst, 1U, 4095U);
    EXPECT_EQ(v, 4095U, "converges to full-scale 4095");
    for (int i = 0; i < 40; i++) v = Analog_FilterStepIirQ4(&fst, 1U, 0U);
    EXPECT_EQ(v, 0U, "converges back to 0");

    /* Scaling min (0) and max (4095) */
    raw_arr[ANALOG_CH_SPEED_IDX]   = 0U;
    raw_arr[ANALOG_CH_RPM_IDX]     = 0U;
    raw_arr[ANALOG_CH_COOLANT_IDX] = 0U;
    raw_arr[ANALOG_CH_FUEL_IDX]    = 0U;
    Analog_ScaleEngineering(raw_arr, &speed_x10, &rpm, &coolant_c, &fuel_pct);
    EXPECT_EQ(speed_x10, 0U, "min speed 0.0");
    EXPECT_EQ(rpm,       0U, "min rpm 0");
    EXPECT_EQ(coolant_c, 50, "min coolant 50C");
    EXPECT_EQ(fuel_pct,  0U, "min fuel 0%");

    raw_arr[ANALOG_CH_SPEED_IDX]   = 4095U;
    raw_arr[ANALOG_CH_RPM_IDX]     = 4095U;
    raw_arr[ANALOG_CH_COOLANT_IDX] = 4095U;
    raw_arr[ANALOG_CH_FUEL_IDX]    = 4095U;
    Analog_ScaleEngineering(raw_arr, &speed_x10, &rpm, &coolant_c, &fuel_pct);
    EXPECT_EQ(speed_x10, 2400U, "max speed 240.0 km/h");
    EXPECT_EQ(rpm,       8000U, "max rpm 8000");
    EXPECT_EQ(coolant_c, 130,   "max coolant 130C");
    EXPECT_EQ(fuel_pct,  100U,  "max fuel 100%");
}

static void test_supervisor_watchdog_miss_window(void)
{
    uint8_t miss[WDOG_WORKER_COUNT] = {0};

    /* All 6 workers check in -> healthy */
    EXPECT_TRUE(Supervisor_StepWatchdog(WDOG_ALL_WORKER_BITS, miss), "all workers checked in");

    /* CanTxTask (bit 4) misses 1 and 2 cycles (1000 ms period case) -> still healthy (<= 2) */
    uint32_t without_cantx = WDOG_ALL_WORKER_BITS & ~WDOG_BIT_CAN_TX;
    EXPECT_TRUE(Supervisor_StepWatchdog(without_cantx, miss), "1 miss (500 ms) allowed");
    EXPECT_TRUE(Supervisor_StepWatchdog(without_cantx, miss), "2 misses (1000 ms) allowed");

    /* 3rd consecutive miss (1500 ms) -> UNHEALTHY, withhold Wdog_Ip_Service! */
    EXPECT_TRUE(!Supervisor_StepWatchdog(without_cantx, miss), "3rd miss (1500 ms) stops WDOG feed");

    /* Once CanTxTask checks in again -> resets miss_cnt to 0 */
    EXPECT_TRUE(Supervisor_StepWatchdog(WDOG_ALL_WORKER_BITS, miss), "recovery resets miss_cnt");
    EXPECT_EQ(miss[4], 0U, "CanTx miss_cnt reset to 0");
}

static void test_review_fixes_task_create_boot_irq_and_ptd_atomicity(void)
{
    StubFreeRTOS_Reset();
    StubRtd_Reset();

    /* Critical #2: xTaskCreate returning errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY (-1) must fail */
    StubFreeRTOS_SetTaskCreateFailAt(3);
    EXPECT_TRUE(!App_CreateAllTasks(), "Critical #2: App_CreateAllTasks detects -1 failure");

    /* Important #5 & Critical #1: Boot order prepares IPC/tasks & masks IRQs before IntCtrl_Ip_Init,
       and protects IP_PTD writes against RMW race */
    StubFreeRTOS_Reset();
    StubRtd_Reset();
    App_BootInitBeforeScheduler();
    EXPECT_TRUE(StubRtd_WasIpcReadyBeforeIrqInit(), "Important #5: IPC & tasks ready + IRQs masked before IntCtrl_Ip_Init");
    EXPECT_TRUE(StubRtd_WasOsIfReadyBeforeAdc(), "Audit #1: OsIf_Init called before ADC/peripheral init");
    EXPECT_EQ(StubRtd_GetUnprotectedPtdWrites(), 0U, "Critical #1: all IP_PTD writes protected");
}

static void test_review_fixes_can_rate_fault_retry_and_activity_tick(void)
{
    CanTxContext_t ctx;

    StubFreeRTOS_Reset();
    StubRtd_Reset();
    VehicleState_Init();

    /* Important #3: Shortening tx_period_ms from 1000 ms to 50 ms takes effect immediately */
    VehicleState_SetTxPeriod(1000U, 0U);
    StubFreeRTOS_SetTick(0U);
    CanTx_InitContext(&ctx, 0U);
    CanTx_StepOnce(&ctx, 0U); /* Sends at t=0, schedules next at t=1000 */
    EXPECT_EQ(StubRtd_GetCanSendCount(CAN_MB_TX_POWERTRAIN), 1U, "initial 0x100 sent at t=0");

    StubFreeRTOS_SetTick(60U);
    VehicleState_SetTxPeriod(50U, 60U); /* Shortened to 50 ms at t=60 (> 0+50) */
    CanTx_StepOnce(&ctx, 0U);
    EXPECT_EQ(StubRtd_GetCanSendCount(CAN_MB_TX_POWERTRAIN), 2U, "Important #3: shortened rate sends immediately at t=60");

    /* Important #4a: Stale s_isrTxSuccessFlag must NOT clear subsequent Can0_ErrorCallback fault */
    Can0_Callback(APP_CAN_INSTANCE, FLEXCAN_EVENT_TX_COMPLETE, CAN_MB_TX_POWERTRAIN, NULL);
    Can0_ErrorCallback(APP_CAN_INSTANCE, FLEXCAN_EVENT_BUSOFF, 0U, NULL);
    CanTx_StepOnce(&ctx, 0U); /* Wake 1 */
    CanTx_StepOnce(&ctx, 0U); /* Wake 2: must NOT falsely clear can_bus_fault */
    EXPECT_TRUE(VehicleState_GetCanBusFault(), "Important #4a: stale TX success does not clear newer bus error");

    /* Important #4b: Transiently BUSY MB1 (< 20 ms) retries immediate 0x101 instead of dropping it */
    uint32_t before_0x101 = StubRtd_GetCanSendCount(CAN_MB_TX_TELLTALES);
    StubRtd_SetMbStatus(CAN_MB_TX_TELLTALES, FLEXCAN_STATUS_BUSY);
    StubFreeRTOS_SetTick(65U);
    CanTx_StepOnce(&ctx, NOTIFY_TX_IMMEDIATE_0X101); /* Transiently busy */
    EXPECT_EQ(StubRtd_GetCanSendCount(CAN_MB_TX_TELLTALES), before_0x101, "deferred while MB1 busy");
    EXPECT_TRUE(CanTx_ComputeWaitTicks(&ctx, 65U) <= 2U, "Important #4b: retry wait capped <= 2 ms");

    StubRtd_SetMbStatus(CAN_MB_TX_TELLTALES, FLEXCAN_STATUS_SUCCESS);
    StubFreeRTOS_SetTick(67U);
    CanTx_StepOnce(&ctx, 0U); /* Retries without needing second notify */
    EXPECT_EQ(StubRtd_GetCanSendCount(CAN_MB_TX_TELLTALES), before_0x101 + 1U, "Important #4b: immediate 0x101 sent on retry");

    /* Important #6: CanApp_HasRecentActivity does not underflow if ISR updates tick after caller sampled stale tick */
    StubFreeRTOS_SetTick(505U);
    Can0_Callback(APP_CAN_INSTANCE, FLEXCAN_EVENT_TX_COMPLETE, CAN_MB_TX_POWERTRAIN, NULL);
    EXPECT_TRUE(CanApp_HasRecentActivity(), "Important #6: no unsigned tick underflow on preemption");
}

static void test_audit_alert_immediate_0x101_canrx_and_blue_led(void)
{
    uint8_t ack_mask = 0U;
    uint8_t prev_active = 0U;
    uint8_t prev_ack = 0U;
    uint8_t prev_unacked = 0U;
    TickType_t phase_origin = 0U;
    CanFrame_t rx_frame;
    VehicleState_t snap;

    StubFreeRTOS_Reset();
    StubRtd_Reset();
    VehicleState_Init();
    App_CreateAllTasks();

    /* Audit #3: P1 overheat from ADC triggers immediate 0x101 TX notify */
    VehicleState_UpdateAnalog(0U, 1200U, 118, 60U);
    AlertTask_StepOnce(&ack_mask, &prev_active, &prev_ack, &prev_unacked, &phase_origin, 0U, 100U);
    EXPECT_EQ(prev_active, P1_BIT_OVERHEAT, "Audit #3: AlertTask detects overheat");
    EXPECT_EQ(StubFreeRTOS_GetNotifyCount(NOTIFY_TX_IMMEDIATE_0X101), 1U, "Audit #3: immediate 0x101 notify on new P1");

    /* Audit #3: SW3 ACK updates ack_mask and triggers another immediate 0x101 TX notify */
    AlertTask_StepOnce(&ack_mask, &prev_active, &prev_ack, &prev_unacked, &phase_origin, EVT_ACK_BTN, 150U);
    EXPECT_EQ(prev_ack, P1_BIT_OVERHEAT, "Audit #3: ACK mask updated");
    EXPECT_EQ(StubFreeRTOS_GetNotifyCount(NOTIFY_TX_IMMEDIATE_0X101), 2U, "Audit #3: immediate 0x101 notify on ACK");

    /* Audit #11: CanRx_ProcessFrame applies 0x200 SET_SIM and PING */
    memset(&rx_frame, 0, sizeof(rx_frame));
    rx_frame.id = CAN_ID_CLUSTER_CMD;
    rx_frame.dlc = 8U;
    rx_frame.data[0] = 0x03U; /* CMD_SET_SIM */
    rx_frame.data[1] = 0x03U; /* TPMS_RL */
    rx_frame.data[2] = 42U;   /* 21.0 PSI */
    EXPECT_TRUE(CanRx_ProcessFrame(&rx_frame, 200U), "Audit #11: CanRx_ProcessFrame accepts 0x200 SET_SIM");
    VehicleState_GetSnapshot(&snap);
    EXPECT_EQ(snap.tpms_rl_x2, 42U, "Audit #11: TPMS RL updated via CanRx_ProcessFrame");

    /* Audit #10: Blue LED solid ON during active CAN, 4Hz blink on fault, OFF when idle */
    for (uint8_t t = 0U; t < 5U; t++) {
        EXPECT_EQ(StatusLed_ComputeBlueLevel(false, true, t), LED_ACTIVE_ON, "Audit #10: Blue LED solid ON when CAN active");
    }
    EXPECT_EQ(StatusLed_ComputeBlueLevel(true, true, 0U), LED_ACTIVE_ON, "Audit #10: Blue LED 4Hz ON phase on fault");
    EXPECT_EQ(StatusLed_ComputeBlueLevel(true, true, 2U), LED_ACTIVE_OFF, "Audit #10: Blue LED 4Hz OFF phase on fault");
    EXPECT_EQ(StatusLed_ComputeBlueLevel(false, false, 0U), LED_ACTIVE_OFF, "Audit #10: Blue LED OFF when idle");
}

int main(void)
{
    test_debounce_3_samples_gear_cycle_and_ack();
    test_iir_filter_q4_and_integer_scaling();
    test_supervisor_watchdog_miss_window();
    test_review_fixes_task_create_boot_irq_and_ptd_atomicity();
    test_review_fixes_can_rate_fault_retry_and_activity_tick();
    test_audit_alert_immediate_0x101_canrx_and_blue_led();

    if (g_failures == 0) {
        printf("PASS: test_task_logic (all assertions green)\n");
        return 0;
    }
    printf("TOTAL FAILURES: %d\n", g_failures);
    return 1;
}
