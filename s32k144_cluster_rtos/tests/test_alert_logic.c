#include <stdio.h>
#include <string.h>
#include "alert_logic.h"

static int g_failures = 0;

#define EXPECT_EQ(actual, expected, msg) do { \
    long long _a = (long long)(actual); \
    long long _e = (long long)(expected); \
    if (_a != _e) { \
        printf("FAIL: %s (line %d): expected 0x%llX (%lld), got 0x%llX (%lld)\n", \
               (msg), __LINE__, _e, _e, _a, _a); \
        g_failures++; \
    } \
} while (0)

static VehicleState_t make_nominal_state(void)
{
    VehicleState_t s;
    memset(&s, 0, sizeof(s));
    s.gear            = GEAR_POS_P;
    s.parking_brake   = true;
    s.speed_x10       = 0U;
    s.rpm             = 850U;
    s.coolant_temp_c  = 88;
    s.fuel_pct        = 72U;
    s.battery_x10     = 138U; /* 13.8 V */
    s.tpms_fl_x2      = 66U;  /* 33.0 PSI */
    s.tpms_fr_x2      = 66U;
    s.tpms_rl_x2      = 64U;  /* 32.0 PSI */
    s.tpms_rr_x2      = 64U;
    return s;
}

static void test_all_7_p1_thresholds_match_telemetry_store(void)
{
    VehicleState_t s = make_nominal_state();
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), 0U, "nominal parked state has 0 P1 faults");

    /* 1. Overheat: 114 -> OK, 115 -> P1_BIT_OVERHEAT */
    s = make_nominal_state();
    s.coolant_temp_c = 114;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), 0U, "coolant 114C not critical");
    s.coolant_temp_c = 115;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), P1_BIT_OVERHEAT, "coolant 115C triggers overheat");

    /* 2. EPB driving: EPB in D at 0 km/h is warning only, speed > 0 is P1 */
    s = make_nominal_state();
    s.gear = GEAR_POS_D;
    s.parking_brake = true;
    s.speed_x10 = 0U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), 0U, "EPB in D at 0 km/h not P1");
    s.speed_x10 = 1U; /* 0.1 km/h */
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), P1_BIT_EPB_DRIVING, "EPB with speed > 0 triggers P1");

    /* 3. Door open: in P at 0 km/h not P1; in R or D or moving -> P1 */
    s = make_nominal_state();
    s.door_alert = true;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), 0U, "door open in P at 0 km/h not P1");
    s.gear = GEAR_POS_R;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), P1_BIT_DOOR_DRIVING, "door open in R triggers P1");
    s.gear = GEAR_POS_P;
    s.door_alert = false;
    s.doors_mask = DOOR_MASK_RR;
    s.parking_brake = false;
    s.speed_x10 = 5U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), P1_BIT_DOOR_DRIVING, "doors_mask open while moving triggers P1");

    /* 4. TPMS: 52 (26.0 PSI) & 80 (40.0 PSI) OK; 51 (25.5 PSI) & 81 (40.5 PSI) P1 */
    s = make_nominal_state();
    s.tpms_fl_x2 = 52U;
    s.tpms_rr_x2 = 80U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), 0U, "TPMS 26.0 and 40.0 PSI boundary OK");
    s.tpms_rl_x2 = 51U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), P1_BIT_TPMS_CRIT, "TPMS < 26.0 PSI triggers P1");
    s.tpms_rl_x2 = 64U;
    s.tpms_fr_x2 = 81U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), P1_BIT_TPMS_CRIT, "TPMS > 40.0 PSI triggers P1");

    /* 5. Fuel: 8% OK, 7% P1 */
    s = make_nominal_state();
    s.fuel_pct = 8U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), 0U, "fuel 8% not P1");
    s.fuel_pct = 7U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), P1_BIT_FUEL_CRIT, "fuel 7% triggers P1");

    /* 6. Seatbelt: 14.9 km/h (149) not P1, 15.0 km/h (150) P1 */
    s = make_nominal_state();
    s.parking_brake = false;
    s.seat_belt_alert = true;
    s.speed_x10 = 149U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), 0U, "seatbelt at 14.9 km/h not P1");
    s.speed_x10 = 150U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), P1_BIT_SEATBELT_CRIT, "seatbelt at 15.0 km/h triggers P1");

    /* 7. Battery: 115 (11.5V) & 152 (15.2V) OK; 114 & 153 P1 */
    s = make_nominal_state();
    s.battery_x10 = 115U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), 0U, "battery 11.5V boundary OK");
    s.battery_x10 = 152U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), 0U, "battery 15.2V boundary OK");
    s.battery_x10 = 114U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), P1_BIT_BATTERY_CRIT, "battery 11.4V triggers P1");
    s.battery_x10 = 153U;
    EXPECT_EQ(AlertLogic_EvaluateP1(&s), P1_BIT_BATTERY_CRIT, "battery 15.3V triggers P1");
}

static void test_ack_latch_autoclear_and_retrigger_cycle(void)
{
    VehicleState_t s = make_nominal_state();
    AlertEvaluation_t ev;
    uint8_t red_lvl = 0xFFU, buz_lvl = 0xFFU;

    /* Step 1: Overheat occurs -> unacked, buzzer beeps */
    s.coolant_temp_c = 120;
    AlertLogic_Step(&s, 0U, 0U, &ev);
    EXPECT_EQ(ev.active_mask, P1_BIT_OVERHEAT, "overheat active");
    EXPECT_EQ(ev.unacked_mask, P1_BIT_OVERHEAT, "overheat unacked");
    EXPECT_EQ(ev.hw_mode, ALERT_HW_UNACKED_ACTIVE, "hw_mode unacked");

    /* Check pin levels: at t=50ms -> buzzer ON (1), red LED ON (0 active-low); at t=250ms -> buzzer OFF (0) */
    AlertLogic_ComputePinStates(ev.hw_mode, 50U, &red_lvl, &buz_lvl);
    EXPECT_EQ(red_lvl, LED_ACTIVE_ON, "unacked t=50ms red LED ON");
    EXPECT_EQ(buz_lvl, BUZZER_ACTIVE_ON, "unacked t=50ms buzzer ON (0..199ms)");

    AlertLogic_ComputePinStates(ev.hw_mode, 250U, &red_lvl, &buz_lvl);
    EXPECT_EQ(buz_lvl, BUZZER_ACTIVE_OFF, "unacked t=250ms buzzer OFF (200..499ms)");

    /* Step 2: User presses SW3 (ACK 0xFF) -> acked, buzzer silenced, red LED steady ON */
    AlertLogic_Step(&s, ev.ack_mask, 0xFFU, &ev);
    EXPECT_EQ(ev.ack_mask, P1_BIT_OVERHEAT, "overheat acked");
    EXPECT_EQ(ev.unacked_mask, 0U, "no unacked faults");
    EXPECT_EQ(ev.hw_mode, ALERT_HW_ACKED_STEADY, "hw_mode steady");

    AlertLogic_ComputePinStates(ev.hw_mode, 50U, &red_lvl, &buz_lvl);
    EXPECT_EQ(red_lvl, LED_ACTIVE_ON, "acked steady red LED ON");
    EXPECT_EQ(buz_lvl, BUZZER_ACTIVE_OFF, "acked steady buzzer OFF");

    /* Step 3: While overheat is ACKed, fuel drops to 5% -> new unacked fault re-enables buzzer! */
    s.fuel_pct = 5U;
    AlertLogic_Step(&s, ev.ack_mask, 0U, &ev);
    EXPECT_EQ(ev.active_mask, P1_BIT_OVERHEAT | P1_BIT_FUEL_CRIT, "2 faults active");
    EXPECT_EQ(ev.ack_mask, P1_BIT_OVERHEAT, "overheat stays acked");
    EXPECT_EQ(ev.unacked_mask, P1_BIT_FUEL_CRIT, "fuel crit unacked");
    EXPECT_EQ(ev.hw_mode, ALERT_HW_UNACKED_ACTIVE, "buzzer resumes for new fault");

    /* Step 4: Both faults resolve -> ack_mask auto-clears to 0, LED & buzzer OFF */
    s.coolant_temp_c = 90;
    s.fuel_pct = 50U;
    AlertLogic_Step(&s, ev.ack_mask, 0U, &ev);
    EXPECT_EQ(ev.active_mask, 0U, "all faults cleared");
    EXPECT_EQ(ev.ack_mask, 0U, "ack_mask auto-cleared");
    EXPECT_EQ(ev.hw_mode, ALERT_HW_IDLE_OFF, "idle OFF");

    AlertLogic_ComputePinStates(ev.hw_mode, 50U, &red_lvl, &buz_lvl);
    EXPECT_EQ(red_lvl, LED_ACTIVE_OFF, "idle red LED OFF (1)");
    EXPECT_EQ(buz_lvl, BUZZER_ACTIVE_OFF, "idle buzzer OFF (0)");

    /* Step 5: Overheat recurs -> must ring again because ack_mask was auto-cleared */
    s.coolant_temp_c = 118;
    AlertLogic_Step(&s, ev.ack_mask, 0U, &ev);
    EXPECT_EQ(ev.unacked_mask, P1_BIT_OVERHEAT, "recurring overheat rings again");
    EXPECT_EQ(ev.hw_mode, ALERT_HW_UNACKED_ACTIVE, "hw_mode back to unacked");
}

int main(void)
{
    test_all_7_p1_thresholds_match_telemetry_store();
    test_ack_latch_autoclear_and_retrigger_cycle();

    if (g_failures == 0) {
        printf("PASS: test_alert_logic (all assertions green)\n");
        return 0;
    }
    printf("TOTAL FAILURES: %d\n", g_failures);
    return 1;
}
