#pragma once

#include <QByteArray>
#include <QVariantMap>
#include <cstdint>

struct DecodedCanFrame {
    bool valid = false;
    uint32_t canId = 0U;
    QVariantMap patch;
    bool hasAliveCounter = false;
    uint8_t aliveCounter = 0U;
};

class CanClusterCodec {
public:
    static constexpr uint32_t kIdPowertrain = 0x100U;
    static constexpr uint32_t kIdTelltales  = 0x101U;
    static constexpr uint32_t kIdTpms       = 0x102U;
    static constexpr uint32_t kIdClusterCmd = 0x200U;

    static constexpr uint8_t kCmdAckAlert = 0x01U;
    static constexpr uint8_t kCmdSetRate  = 0x02U;
    static constexpr uint8_t kCmdSetSim   = 0x03U;
    static constexpr uint8_t kCmdPing     = 0x04U;

    static constexpr uint8_t kSimClearAll = 0xFFU;

    static DecodedCanFrame decodeFrame(uint32_t canId, const QByteArray &payload);

    static QByteArray encodeAckAlert(uint8_t ackMask = 0x7FU);
    static QByteArray encodeSetRate(uint16_t periodMs);
    static QByteArray encodeSetSim(uint8_t fieldId, uint16_t value);
    static QByteArray encodeClearSim();
    static QByteArray encodePing();
};
