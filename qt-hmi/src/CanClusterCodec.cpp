#include "CanClusterCodec.h"

#include <QString>
#include <algorithm>

namespace {

uint16_t readU16LE(const uint8_t *bytes, int offset) {
    return static_cast<uint16_t>(bytes[offset]) |
           (static_cast<uint16_t>(bytes[offset + 1]) << 8U);
}

QString gearFromCode(uint8_t code) {
    switch (code & 0x03U) {
        case 0U: return QStringLiteral("P");
        case 1U: return QStringLiteral("R");
        case 2U: return QStringLiteral("N");
        case 3U: return QStringLiteral("D");
        default: return QStringLiteral("P");
    }
}

} // namespace

DecodedCanFrame CanClusterCodec::decodeFrame(uint32_t canId, const QByteArray &payload) {
    DecodedCanFrame out;
    out.canId = canId;

    if (payload.size() < 8) {
        return out;
    }

    const auto *b = reinterpret_cast<const uint8_t *>(payload.constData());

    if (canId == kIdPowertrain) {
        const uint16_t speedX10 = readU16LE(b, 0);
        const uint16_t rpm      = readU16LE(b, 2);
        const int coolantC      = static_cast<int>(b[4]) - 40;
        const int fuelPct       = std::clamp(static_cast<int>(b[5]), 0, 100);
        const double battV      = std::clamp(static_cast<double>(b[6]) / 10.0, 10.0, 15.5);
        const uint8_t byte7     = b[7];

        out.patch.insert(QStringLiteral("speed_sim"), std::clamp(static_cast<double>(speedX10) / 10.0, 0.0, 240.0));
        out.patch.insert(QStringLiteral("rpm_sim"), std::clamp(static_cast<int>(rpm), 0, 8000));
        out.patch.insert(QStringLiteral("coolant_temp_sim"), std::clamp(coolantC, 50, 130));
        out.patch.insert(QStringLiteral("fuel_sim"), fuelPct);
        out.patch.insert(QStringLiteral("batteries"), battV);
        out.patch.insert(QStringLiteral("gear_position"), gearFromCode(byte7));
        out.hasAliveCounter = true;
        out.aliveCounter    = static_cast<uint8_t>((byte7 >> 4U) & 0x0FU);
        out.valid           = true;
        return out;
    }

    if (canId == kIdTelltales) {
        const uint8_t flags     = b[0];
        const uint8_t doorsMask = static_cast<uint8_t>(b[1] & 0x0FU);
        const uint8_t alertMask = static_cast<uint8_t>(b[2] & 0x7FU);
        const uint8_t ackMask   = static_cast<uint8_t>(b[3] & 0x7FU);

        out.patch.insert(QStringLiteral("turn_left"), (flags & (1U << 0U)) != 0U);
        out.patch.insert(QStringLiteral("turn_right"), (flags & (1U << 1U)) != 0U);
        out.patch.insert(QStringLiteral("hazard_light"), (flags & (1U << 2U)) != 0U);
        out.patch.insert(QStringLiteral("parking_brake"), (flags & (1U << 3U)) != 0U);
        out.patch.insert(QStringLiteral("seat_belt_alert"), (flags & (1U << 4U)) != 0U);
        out.patch.insert(QStringLiteral("door_alert"), (flags & (1U << 5U)) != 0U);

        out.patch.insert(QStringLiteral("door_fl"), (doorsMask & (1U << 0U)) != 0U);
        out.patch.insert(QStringLiteral("door_fr"), (doorsMask & (1U << 1U)) != 0U);
        out.patch.insert(QStringLiteral("door_rl"), (doorsMask & (1U << 2U)) != 0U);
        out.patch.insert(QStringLiteral("door_rr"), (doorsMask & (1U << 3U)) != 0U);

        out.patch.insert(QStringLiteral("alert_mask"), static_cast<int>(alertMask));
        out.patch.insert(QStringLiteral("ack_mask"), static_cast<int>(ackMask));
        out.valid = true;
        return out;
    }

    if (canId == kIdTpms) {
        out.patch.insert(QStringLiteral("tpms_fl"), std::clamp(static_cast<double>(b[0]) * 0.5, 0.0, 50.0));
        out.patch.insert(QStringLiteral("tpms_fr"), std::clamp(static_cast<double>(b[1]) * 0.5, 0.0, 50.0));
        out.patch.insert(QStringLiteral("tpms_rl"), std::clamp(static_cast<double>(b[2]) * 0.5, 0.0, 50.0));
        out.patch.insert(QStringLiteral("tpms_rr"), std::clamp(static_cast<double>(b[3]) * 0.5, 0.0, 50.0));
        out.valid = true;
        return out;
    }

    return out;
}

QByteArray CanClusterCodec::encodeAckAlert(uint8_t ackMask) {
    QByteArray frame(8, '\0');
    frame[0] = static_cast<char>(kCmdAckAlert);
    frame[1] = static_cast<char>(ackMask);
    return frame;
}

QByteArray CanClusterCodec::encodeSetRate(uint16_t periodMs) {
    const uint16_t clamped = std::clamp<uint16_t>(periodMs, 20U, 1000U);
    QByteArray frame(8, '\0');
    frame[0] = static_cast<char>(kCmdSetRate);
    frame[1] = static_cast<char>(clamped & 0xFFU);
    frame[2] = static_cast<char>((clamped >> 8U) & 0xFFU);
    return frame;
}

QByteArray CanClusterCodec::encodeSetSim(uint8_t fieldId, uint16_t value) {
    QByteArray frame(8, '\0');
    frame[0] = static_cast<char>(kCmdSetSim);
    frame[1] = static_cast<char>(fieldId);
    frame[2] = static_cast<char>(value & 0xFFU);
    frame[3] = static_cast<char>((value >> 8U) & 0xFFU);
    return frame;
}

QByteArray CanClusterCodec::encodeClearSim() {
    QByteArray frame(8, '\0');
    frame[0] = static_cast<char>(kCmdSetSim);
    frame[1] = static_cast<char>(kSimClearAll);
    return frame;
}

QByteArray CanClusterCodec::encodePing() {
    QByteArray frame(8, '\0');
    frame[0] = static_cast<char>(kCmdPing);
    return frame;
}
