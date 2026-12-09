#include "S32K144CanBridge.h"
#include "CanClusterCodec.h"

#include <QByteArray>

#ifdef __linux__
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace {
constexpr qint64 kCanLinkTimeoutMs = 500;
}

S32K144CanBridge::S32K144CanBridge(QObject *parent)
    : QObject(parent) {
    const QByteArray envIface = qgetenv("HMI_CAN_IFACE");
    m_ifaceName = envIface.isEmpty() ? QStringLiteral("can0") : QString::fromUtf8(envIface).trimmed();

    m_watchdogTimer.setInterval(250);
    connect(&m_watchdogTimer, &QTimer::timeout, this, &S32K144CanBridge::checkLinkTimeout);
}

S32K144CanBridge::~S32K144CanBridge() {
    disconnectInterface();
}

void S32K144CanBridge::setInterfaceName(const QString &ifaceName) {
    const QString trimmed = ifaceName.trimmed();
    if (trimmed.isEmpty() || trimmed == m_ifaceName) {
        return;
    }
    m_ifaceName = trimmed;
    emit interfaceNameChanged();
}

void S32K144CanBridge::toggleConnection(const QString &ifaceName) {
    if (isConnected()) {
        disconnectInterface();
    } else {
        connectInterface(ifaceName);
    }
}

void S32K144CanBridge::connectInterface(const QString &ifaceName) {
    if (!ifaceName.trimmed().isEmpty()) {
        setInterfaceName(ifaceName);
    }
    if (isConnected()) {
        return;
    }

#ifdef __linux__
    const int fd = ::socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (fd < 0) {
        emit statusChanged(QStringLiteral("error"),
                           QStringLiteral("Không tạo được SocketCAN (%1): %2")
                               .arg(m_ifaceName, QString::fromLocal8Bit(std::strerror(errno))),
                           false);
        return;
    }

    struct ifreq ifr {};
    const QByteArray ifaceBytes = m_ifaceName.toUtf8();
    if (ifaceBytes.size() >= static_cast<int>(sizeof(ifr.ifr_name))) {
        ::close(fd);
        emit statusChanged(QStringLiteral("error"),
                           QStringLiteral("Tên giao diện CAN quá dài: %1").arg(m_ifaceName),
                           false);
        return;
    }
    std::strncpy(ifr.ifr_name, ifaceBytes.constData(), sizeof(ifr.ifr_name) - 1U);

    if (::ioctl(fd, SIOCGIFINDEX, &ifr) < 0) {
        const int err = errno;
        ::close(fd);
        emit statusChanged(QStringLiteral("error"),
                           QStringLiteral("Không tìm thấy %1 (%2). Hãy bật: ip link set %1 up type can bitrate 500000")
                               .arg(m_ifaceName, QString::fromLocal8Bit(std::strerror(err))),
                           false);
        return;
    }

    struct can_filter filters[3] = {
        { CanClusterCodec::kIdPowertrain, CAN_SFF_MASK },
        { CanClusterCodec::kIdTelltales,  CAN_SFF_MASK },
        { CanClusterCodec::kIdTpms,       CAN_SFF_MASK }
    };
    (void)::setsockopt(fd, SOL_CAN_RAW, CAN_RAW_FILTER, filters, sizeof(filters));

    const int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags >= 0) {
        (void)::fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }

    struct sockaddr_can addr {};
    addr.can_family  = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (::bind(fd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) < 0) {
        const int err = errno;
        ::close(fd);
        emit statusChanged(QStringLiteral("error"),
                           QStringLiteral("Không bind được %1: %2")
                               .arg(m_ifaceName, QString::fromLocal8Bit(std::strerror(err))),
                           false);
        return;
    }

    m_sockFd = fd;
    m_hasPowertrainRx = false;
    m_hasPrevAlive = false;
    m_linkAlive = false;
    m_lastPowertrainTimer.invalidate();
    m_aliveChangeTimer.invalidate();

    m_notifier = new QSocketNotifier(m_sockFd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &S32K144CanBridge::handleSocketReadable);
    m_watchdogTimer.start();

    emit statusChanged(QStringLiteral("connected"),
                       QStringLiteral("Đang nghe SocketCAN %1 @ 500 kbps").arg(m_ifaceName),
                       false);
    (void)sendPing();
#else
    emit statusChanged(QStringLiteral("unsupported"),
                       QStringLiteral("SocketCAN (%1) chỉ chạy trên Linux / Raspberry Pi 4").arg(m_ifaceName),
                       false);
#endif
}

void S32K144CanBridge::closeSocketQuietly() {
    m_watchdogTimer.stop();
    if (m_notifier != nullptr) {
        m_notifier->setEnabled(false);
        m_notifier->deleteLater();
        m_notifier = nullptr;
    }
#ifdef __linux__
    if (m_sockFd >= 0) {
        ::close(m_sockFd);
        m_sockFd = -1;
    }
#else
    m_sockFd = -1;
#endif
    m_hasPowertrainRx = false;
    m_hasPrevAlive = false;
    m_linkAlive = false;
}

void S32K144CanBridge::disconnectInterface() {
    closeSocketQuietly();
    emit statusChanged(QStringLiteral("disconnected"),
                       QStringLiteral("Đã ngắt SocketCAN %1").arg(m_ifaceName),
                       false);
}

void S32K144CanBridge::handleFatalReadError(const QString &errorDetail) {
    closeSocketQuietly();
    emit statusChanged(QStringLiteral("error"),
                       QStringLiteral("Lỗi đọc SocketCAN %1: %2").arg(m_ifaceName, errorDetail),
                       false);
}

bool S32K144CanBridge::ackAlerts(int ackMask) {
    return sendFrame0x200(CanClusterCodec::encodeAckAlert(static_cast<uint8_t>(ackMask & 0xFF)));
}

bool S32K144CanBridge::setTxRate(int periodMs) {
    const uint16_t clamped = static_cast<uint16_t>(qBound(20, periodMs, 1000));
    return sendFrame0x200(CanClusterCodec::encodeSetRate(clamped));
}

bool S32K144CanBridge::setSimOverride(int fieldId, int value) {
    return sendFrame0x200(CanClusterCodec::encodeSetSim(static_cast<uint8_t>(fieldId & 0xFF),
                                                        static_cast<uint16_t>(value & 0xFFFF)));
}

bool S32K144CanBridge::clearSimOverrides() {
    return sendFrame0x200(CanClusterCodec::encodeClearSim());
}

bool S32K144CanBridge::sendPing() {
    return sendFrame0x200(CanClusterCodec::encodePing());
}

bool S32K144CanBridge::sendFrame0x200(const QByteArray &payload) {
    if (!isConnected() || payload.size() != 8) {
        return false;
    }
#ifdef __linux__
    struct can_frame frame {};
    frame.can_id  = CanClusterCodec::kIdClusterCmd;
    frame.can_dlc = 8;
    std::memcpy(frame.data, payload.constData(), 8U);
    const ssize_t written = ::write(m_sockFd, &frame, sizeof(frame));
    return written == static_cast<ssize_t>(sizeof(frame));
#else
    return false;
#endif
}

void S32K144CanBridge::handleDecodedFrame(uint32_t canId, const QByteArray &payload) {
    const DecodedCanFrame decoded = CanClusterCodec::decodeFrame(canId, payload);
    if (!decoded.valid) {
        return;
    }

    if (decoded.hasAliveCounter) {
        m_lastPowertrainTimer.restart();
        m_hasPowertrainRx = true;

        if (!m_hasPrevAlive || (decoded.aliveCounter != m_prevAliveCounter)) {
            m_prevAliveCounter = decoded.aliveCounter;
            m_hasPrevAlive = true;
            m_aliveChangeTimer.restart();
            if (!m_linkAlive) {
                m_linkAlive = true;
                emit statusChanged(QStringLiteral("connected"),
                                   QStringLiteral("Đã kết nối S32K144 CAN (%1 @ 500 kbps)").arg(m_ifaceName),
                                   true);
            }
        }
    }

    emit telemetryPatched(decoded.patch);
}

void S32K144CanBridge::handleSocketReadable() {
#ifdef __linux__
    if (m_sockFd < 0) {
        return;
    }
    struct can_frame frame {};
    while (true) {
        const ssize_t nbytes = ::read(m_sockFd, &frame, sizeof(frame));
        if (nbytes < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            handleFatalReadError(QString::fromLocal8Bit(std::strerror(errno)));
            break;
        }
        if (nbytes == static_cast<ssize_t>(sizeof(frame)) &&
            (frame.can_id & CAN_EFF_FLAG) == 0U &&
            (frame.can_id & CAN_RTR_FLAG) == 0U &&
            (frame.can_id & CAN_ERR_FLAG) == 0U) {
            const uint32_t stdId = frame.can_id & CAN_SFF_MASK;
            const QByteArray payload(reinterpret_cast<const char *>(frame.data),
                                     qMin<int>(frame.can_dlc, 8));
            handleDecodedFrame(stdId, payload);
        }
    }
#endif
}

void S32K144CanBridge::checkLinkTimeout() {
    if (!isConnected() || !m_hasPowertrainRx) {
        return;
    }
    const bool staleFrame = m_lastPowertrainTimer.elapsed() > kCanLinkTimeoutMs;
    const bool frozenAlive = m_hasPrevAlive && (m_aliveChangeTimer.elapsed() > kCanLinkTimeoutMs);
    if ((staleFrame || frozenAlive) && m_linkAlive) {
        m_linkAlive = false;
        emit statusChanged(QStringLiteral("connected"),
                           QStringLiteral("Mất tín hiệu S32K144 trên %1 (>500 ms)").arg(m_ifaceName),
                           false);
    }
}
