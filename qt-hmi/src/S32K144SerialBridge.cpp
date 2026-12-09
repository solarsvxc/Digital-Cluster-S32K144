#include "S32K144SerialBridge.h"

#ifdef HMI_HAS_SERIALPORT
#include <QSerialPortInfo>
#endif

S32K144SerialBridge::S32K144SerialBridge(QObject *parent)
    : QObject(parent) {
#ifdef HMI_HAS_SERIALPORT
    connect(&m_serial, &QSerialPort::readyRead, this, &S32K144SerialBridge::handleReadyRead);
    connect(&m_serial, &QSerialPort::errorOccurred, this, &S32K144SerialBridge::handleError);
#endif
}

S32K144SerialBridge::~S32K144SerialBridge() {
#ifdef HMI_HAS_SERIALPORT
    if (m_serial.isOpen()) {
        m_serial.close();
    }
#endif
}

void S32K144SerialBridge::toggleConnection(int baudRate) {
#ifdef HMI_HAS_SERIALPORT
    if (m_serial.isOpen()) {
        disconnectPort();
    } else {
        connectFirstAvailable(baudRate);
    }
#else
    Q_UNUSED(baudRate)
    emit statusChanged(QStringLiteral("unsupported"),
                       QStringLiteral("Bản build không bật Qt6::SerialPort"));
#endif
}

void S32K144SerialBridge::connectFirstAvailable(int baudRate) {
#ifdef HMI_HAS_SERIALPORT
    const auto ports = QSerialPortInfo::availablePorts();
    if (ports.isEmpty()) {
        emit statusChanged(QStringLiteral("error"),
                           QStringLiteral("Không tìm thấy cổng UART S32K144"));
        return;
    }

    QSerialPortInfo selected = ports.first();
    for (const auto &info : ports) {
        const QString desc = info.description().toLower();
        if (desc.contains(QStringLiteral("opensda")) ||
            desc.contains(QStringLiteral("j-link")) ||
            desc.contains(QStringLiteral("usb")) ||
            desc.contains(QStringLiteral("uart"))) {
            selected = info;
            break;
        }
    }

    m_serial.setPort(selected);
    m_serial.setBaudRate(baudRate);
    m_serial.setDataBits(QSerialPort::Data8);
    m_serial.setParity(QSerialPort::NoParity);
    m_serial.setStopBits(QSerialPort::OneStop);
    m_serial.setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial.open(QIODevice::ReadOnly)) {
        emit statusChanged(QStringLiteral("error"),
                           QStringLiteral("Không mở được %1: %2")
                               .arg(selected.portName(), m_serial.errorString()));
        return;
    }

    m_buffer.clear();
    emit statusChanged(QStringLiteral("connected"),
                       QStringLiteral("Đã kết nối %1 @ %2 bps")
                           .arg(selected.portName())
                           .arg(baudRate));
#else
    Q_UNUSED(baudRate)
    emit statusChanged(QStringLiteral("unsupported"),
                       QStringLiteral("Bản build không bật Qt6::SerialPort"));
#endif
}

void S32K144SerialBridge::disconnectPort() {
#ifdef HMI_HAS_SERIALPORT
    if (m_serial.isOpen()) {
        m_serial.close();
    }
#endif
    m_buffer.clear();
    emit statusChanged(QStringLiteral("disconnected"),
                       QStringLiteral("Đã ngắt kết nối Serial"));
}

void S32K144SerialBridge::processIncomingBytes(const QByteArray &chunk) {
    if (chunk.isEmpty()) {
        return;
    }
    m_buffer.append(chunk);
    while (true) {
        const int idx = m_buffer.indexOf('\n');
        if (idx < 0) {
            if (m_buffer.size() > kMaxBufferBytes) {
                m_buffer.clear();
            }
            break;
        }
        const QByteArray rawLine = m_buffer.left(idx).trimmed();
        m_buffer.remove(0, idx + 1);
        if (!rawLine.isEmpty() && rawLine.size() <= kMaxBufferBytes) {
            emit telemetryLineReceived(QString::fromUtf8(rawLine));
        }
    }
}

void S32K144SerialBridge::handleReadyRead() {
#ifdef HMI_HAS_SERIALPORT
    processIncomingBytes(m_serial.readAll());
#endif
}

#ifdef HMI_HAS_SERIALPORT
void S32K144SerialBridge::handleError(QSerialPort::SerialPortError error) {
    if (error == QSerialPort::NoError || !m_serial.isOpen()) return;
    emit statusChanged(QStringLiteral("error"), m_serial.errorString());
}
#endif
