#include <stdio.h>
#include <string.h>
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

static void test_pack_0x100_little_endian_and_alive_nibble(void)
{
    VehicleState_t s;
    uint8_t buf[8] = {0};
    memset(&s, 0, sizeof(s));

    s.speed_x10      = 1085U;  /* 108.5 km/h -> 0x043D: LE [0]=0x3D, [1]=0x04 */
    s.rpm            = 2650U;  /* 2650 RPM   -> 0x0A5A: LE [2]=0x5A, [3]=0x0A */
    s.coolant_temp_c = 92;     /* 92 + 40 = 132 (0x84)                        */
    s.fuel_pct       = 64U;    /* 64 %                                        */
    s.battery_x10    = 141U;   /* 14.1 V                                      */
    s.gear           = GEAR_POS_D; /* 3                                       */

    CanProto_PackPowertrain0x100(&s, 0x1AU, buf); /* alive_counter wraps & 0x0F -> 0x0A */

    EXPECT_EQ(buf[0], 0x3DU, "0x100 speed LSB");
    EXPECT_EQ(buf[1], 0x04U, "0x100 speed MSB");
    EXPECT_EQ(buf[2], 0x5AU, "0x100 rpm LSB");
    EXPECT_EQ(buf[3], 0x0AU, "0x100 rpm MSB");
    EXPECT_EQ(buf[4], 132U,  "0x100 coolant + 40");
    EXPECT_EQ(buf[5], 64U,   "0x100 fuel_pct");
    EXPECT_EQ(buf[6], 141U,  "0x100 battery_x10");
    EXPECT_EQ(buf[7], (uint8_t)((0x0AU << 4U) | 0x03U), "0x100 alive nibble + gear D");
}

static void test_pack_0x101_telltales_doors_and_alerts(void)
{
    VehicleState_t s;
    uint8_t buf[8];
    memset(&s, 0, sizeof(s));
    memset(buf, 0xFF, sizeof(buf));

    s.turn_left       = true;
    s.turn_right      = false;
    s.hazard_light    = true;
    s.parking_brake   = true;
    s.seat_belt_alert = true;
    s.door_alert      = true;
    s.doors_mask      = DOOR_MASK_FL | DOOR_MASK_RL; /* 0x05 */
    s.alert_mask      = 0x55U; /* 7-bit mask -> 0x55 */
    s.ack_mask        = 0x11U;

    CanProto_PackTelltales0x101(&s, buf);

    /* bit0(TL)=1, bit1(TR)=0, bit2(HAZ)=1, bit3(EPB)=1, bit4(SB)=1, bit5(DOOR)=1 => 0x3D */
    EXPECT_EQ(buf[0], 0x3DU, "0x101 telltale flags");
    EXPECT_EQ(buf[1], 0x05U, "0x101 doors_mask");
    EXPECT_EQ(buf[2], 0x55U, "0x101 alert_mask 7-bit");
    EXPECT_EQ(buf[3], 0x11U, "0x101 ack_mask 7-bit");
    EXPECT_EQ(buf[4], 0x00U, "0x101 reserved[4]");
    EXPECT_EQ(buf[7], 0x00U, "0x101 reserved[7]");
}

static void test_pack_0x102_tpms_pressures_and_2bit_status(void)
{
    VehicleState_t s;
    uint8_t buf[8];
    memset(&s, 0, sizeof(s));
    memset(buf, 0xAA, sizeof(buf));

    s.tpms_fl_x2 = 66U; /* 33.0 PSI -> Normal   (00) */
    s.tpms_fr_x2 = 56U; /* 28.0 PSI -> Warning  (01) */
    s.tpms_rl_x2 = 42U; /* 21.0 PSI -> Critical (10) */
    s.tpms_rr_x2 = 74U; /* 37.0 PSI -> Warning  (01) */

    CanProto_PackTpms0x102(&s, buf);

    EXPECT_EQ(buf[0], 66U, "0x102 FL");
    EXPECT_EQ(buf[1], 56U, "0x102 FR");
    EXPECT_EQ(buf[2], 42U, "0x102 RL");
    EXPECT_EQ(buf[3], 74U, "0x102 RR");
    /* [1:0]=00, [3:2]=01, [5:4]=10, [7:6]=01 => 0b01_10_01_00 = 0x64 */
    EXPECT_EQ(buf[4], 0x64U, "0x102 2-bit per-wheel status");
    EXPECT_EQ(buf[5], 0x00U, "0x102 reserved[5]");
    EXPECT_EQ(buf[7], 0x00U, "0x102 reserved[7]");
}

static void test_parse_0x200_commands_and_rate_clamping(void)
{
    CanClusterCmd_t cmd;

    /* 1. ACK Alert */
    const uint8_t ack_frame[8] = { 0x01U, 0x7FU, 0, 0, 0, 0, 0, 0 };
    EXPECT_TRUE(CanProto_ParseClusterCmd0x200(0x200UL, 8U, ack_frame, &cmd), "parse ACK");
    EXPECT_EQ(cmd.type, CAN_CMD_ACK_ALERT, "cmd ACK type");
    EXPECT_EQ(cmd.ack_req_mask, 0x7FU, "cmd ACK mask");

    /* 2. SET_RATE clamp low (< 20 -> 20) & high (> 1000 -> 1000) & valid (200) */
    const uint8_t rate_low[8]  = { 0x02U, 0x05U, 0x00U, 0, 0, 0, 0, 0 }; /* 5 ms */
    const uint8_t rate_high[8] = { 0x02U, 0xDCU, 0x05U, 0, 0, 0, 0, 0 }; /* 1500 ms */
    const uint8_t rate_ok[8]   = { 0x02U, 0xC8U, 0x00U, 0, 0, 0, 0, 0 }; /* 200 ms */

    EXPECT_TRUE(CanProto_ParseClusterCmd0x200(0x200UL, 8U, rate_low, &cmd), "parse rate low");
    EXPECT_EQ(cmd.rate_ms, 20U, "rate clamped to 20 ms");

    EXPECT_TRUE(CanProto_ParseClusterCmd0x200(0x200UL, 8U, rate_high, &cmd), "parse rate high");
    EXPECT_EQ(cmd.rate_ms, 1000U, "rate clamped to 1000 ms");

    EXPECT_TRUE(CanProto_ParseClusterCmd0x200(0x200UL, 8U, rate_ok, &cmd), "parse rate 200");
    EXPECT_EQ(cmd.rate_ms, 200U, "rate 200 ms");

    /* 3. SET_SIM */
    const uint8_t sim_frame[8] = { 0x03U, SIM_FIELD_TPMS_RL_X2, 42U, 0x00U, 0, 0, 0, 0 };
    EXPECT_TRUE(CanProto_ParseClusterCmd0x200(0x200UL, 8U, sim_frame, &cmd), "parse SET_SIM");
    EXPECT_EQ(cmd.type, CAN_CMD_SET_SIM, "cmd SET_SIM");
    EXPECT_EQ(cmd.sim_field_id, SIM_FIELD_TPMS_RL_X2, "sim field TPMS_RL");
    EXPECT_EQ(cmd.sim_value, 42U, "sim val 42");

    /* 4. PING */
    const uint8_t ping_frame[8] = { 0x04U, 0, 0, 0, 0, 0, 0, 0 };
    EXPECT_TRUE(CanProto_ParseClusterCmd0x200(0x200UL, 8U, ping_frame, &cmd), "parse PING");
    EXPECT_EQ(cmd.type, CAN_CMD_PING, "cmd PING");

    /* 5. Reject wrong ID, short DLC, unknown cmd */
    EXPECT_TRUE(!CanProto_ParseClusterCmd0x200(0x201UL, 8U, ping_frame, &cmd), "reject ID 0x201");
    EXPECT_TRUE(!CanProto_ParseClusterCmd0x200(0x200UL, 3U, sim_frame, &cmd),  "reject short DLC for SET_SIM");
    const uint8_t bad_cmd[8] = { 0x99U, 0, 0, 0, 0, 0, 0, 0 };
    EXPECT_TRUE(!CanProto_ParseClusterCmd0x200(0x200UL, 8U, bad_cmd, &cmd), "reject unknown cmd");
}

int main(void)
{
    test_pack_0x100_little_endian_and_alive_nibble();
    test_pack_0x101_telltales_doors_and_alerts();
    test_pack_0x102_tpms_pressures_and_2bit_status();
    test_parse_0x200_commands_and_rate_clamping();

    if (g_failures == 0) {
        printf("PASS: test_can_protocol (all assertions green)\n");
        return 0;
    }
    printf("TOTAL FAILURES: %d\n", g_failures);
    return 1;
}
