#include <stdio.h>
#include <string.h>
#include "vehicle_state.h"
#include "can_protocol.h"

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

static void test_init_defaults_and_ipc_handles(void)
{
    VehicleState_t snap;
    StubFreeRTOS_Reset();

    EXPECT_TRUE(VehicleState_Init(), "VehicleState_Init succeeds");
    EXPECT_TRUE(g_stateMutex  != NULL, "g_stateMutex created");
    EXPECT_TRUE(g_alertEvents != NULL, "g_alertEvents created");
    EXPECT_TRUE(g_wdogEvents  != NULL, "g_wdogEvents created");
    EXPECT_TRUE(g_canRxQueue  != NULL, "g_canRxQueue created");

    EXPECT_TRUE(VehicleState_GetSnapshot(&snap), "GetSnapshot succeeds");
    EXPECT_EQ(snap.gear,           GEAR_POS_P,            "default gear P");
    EXPECT_EQ(snap.parking_brake,  1,                     "default EPB engaged");
    EXPECT_EQ(snap.battery_x10,    BATTERY_X10_DEFAULT,   "default battery 13.8V");
    EXPECT_EQ(snap.tpms_fl_x2,     TPMS_FL_X2_DEFAULT,    "default TPMS FL 33.0 PSI");
    EXPECT_EQ(snap.tpms_rl_x2,     TPMS_RL_X2_DEFAULT,    "default TPMS RL 32.0 PSI");
    EXPECT_EQ(snap.tx_period_ms,   CAN_TX_PERIOD_DEFAULT_MS, "default TX period 50 ms");
    EXPECT_EQ(StubFreeRTOS_GetMutexLockBalance(), 0U,     "mutex unlocked after snapshot");
}

static void test_analog_respects_override_mask_and_clear_sim_restores(void)
{
    VehicleState_t snap;
    StubFreeRTOS_Reset();
    VehicleState_Init();

    /* Normal analog update writes all 4 channels */
    EXPECT_TRUE(VehicleState_UpdateAnalog(800U, 2500U, 92, 65U), "UpdateAnalog normal");
    VehicleState_GetSnapshot(&snap);
    EXPECT_EQ(snap.speed_x10,      800U,  "speed updated");
    EXPECT_EQ(snap.rpm,            2500U, "rpm updated");
    EXPECT_EQ(snap.coolant_temp_c, 92,    "coolant updated");
    EXPECT_EQ(snap.fuel_pct,       65U,   "fuel updated");

    /* Lock speed=1800 and TPMS_RL=42 via SET_SIM */
    EXPECT_TRUE(VehicleState_ApplySimOverride(SIM_FIELD_SPEED_X10, 1800U, 100U), "override speed");
    EXPECT_TRUE(VehicleState_ApplySimOverride(SIM_FIELD_TPMS_RL_X2, 42U, 105U),  "override TPMS RL");

    /* Subsequent ADC scan must NOT overwrite speed_x10, while updating rpm/coolant/fuel */
    EXPECT_TRUE(VehicleState_UpdateAnalog(300U, 3100U, 95, 60U), "UpdateAnalog with speed locked");
    VehicleState_GetSnapshot(&snap);
    EXPECT_EQ(snap.speed_x10,  1800U, "speed stayed locked by override_mask");
    EXPECT_EQ(snap.rpm,        3100U, "rpm updated freely");
    EXPECT_EQ(snap.tpms_rl_x2, 42U,   "TPMS RL overridden to 21.0 PSI");
    EXPECT_EQ(snap.last_rx_tick, 105U, "last_rx_tick tracked");

    /* CLEAR_SIM unlocks analog channels and restores hybrid defaults for TPMS/Battery */
    EXPECT_TRUE(VehicleState_ApplySimOverride(SIM_FIELD_CLEAR_ALL, 0U, 200U), "CLEAR_SIM");
    EXPECT_TRUE(VehicleState_UpdateAnalog(300U, 3100U, 95, 60U), "UpdateAnalog after CLEAR_SIM");
    VehicleState_GetSnapshot(&snap);
    EXPECT_EQ(snap.override_mask, 0U,                 "override_mask cleared");
    EXPECT_EQ(snap.speed_x10,     300U,               "speed unlocked & updated from ADC");
    EXPECT_EQ(snap.tpms_rl_x2,    TPMS_RL_X2_DEFAULT, "TPMS RL restored to 32.0 PSI");
    EXPECT_EQ(StubFreeRTOS_GetMutexLockBalance(), 0U, "mutex balance 0");
}

static void test_digital_doors_mask_and_can_ack_consume(void)
{
    VehicleState_t snap;
    StubFreeRTOS_Reset();
    VehicleState_Init();

    EXPECT_TRUE(VehicleState_UpdateDigital(GEAR_POS_D, true, false, false, false, true, true), "UpdateDigital");
    VehicleState_GetSnapshot(&snap);
    EXPECT_EQ(snap.gear,       GEAR_POS_D,   "gear D");
    EXPECT_EQ(snap.doors_mask, DOOR_MASK_FL, "single switch maps to FL door");

    EXPECT_TRUE(VehicleState_LatchCanAckRequest(0x09U, 500U), "latch ACK 0x09");
    EXPECT_TRUE(VehicleState_LatchCanAckRequest(0x10U, 510U), "latch ACK 0x10");
    EXPECT_EQ(VehicleState_ConsumeCanAckRequest(), 0x19U, "consume merged ACK mask");
    EXPECT_EQ(VehicleState_ConsumeCanAckRequest(), 0x00U, "second consume empty");

    /* Mutex timeout graceful failure */
    StubFreeRTOS_SetMutexFailNext(1);
    EXPECT_TRUE(!VehicleState_GetSnapshot(&snap), "graceful false on mutex timeout");
    EXPECT_EQ(StubFreeRTOS_GetMutexLockBalance(), 0U, "mutex balance remains 0");
}

int main(void)
{
    test_init_defaults_and_ipc_handles();
    test_analog_respects_override_mask_and_clear_sim_restores();
    test_digital_doors_mask_and_can_ack_consume();

    if (g_failures == 0) {
        printf("PASS: test_vehicle_state (all assertions green)\n");
        return 0;
    }
    printf("TOTAL FAILURES: %d\n", g_failures);
    return 1;
}
