#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>

#ifdef HMI_HAS_SERIALPORT
#include <QSerialPort>
#endif

class S32K144SerialBridge : public QObject {
    Q_OBJECT
public:
    static constexpr int kMaxBufferBytes = 4096;

    explicit S32K144SerialBridge(QObject *parent = nullptr);
    ~S32K144SerialBridge() override;

    Q_INVOKABLE void toggleConnection(int baudRate = 115200);
    Q_INVOKABLE void connectFirstAvailable(int baudRate = 115200);
    Q_INVOKABLE void disconnectPort();

    void processIncomingBytes(const QByteArray &chunk);
    int bufferedByteCount() const { return m_buffer.size(); }

signals:
    void telemetryLineReceived(const QString &line);
    void statusChanged(const QString &status, const QString &message);

private slots:
    void handleReadyRead();
#ifdef HMI_HAS_SERIALPORT
    void handleError(QSerialPort::SerialPortError error);
#endif

private:
#ifdef HMI_HAS_SERIALPORT
    QSerialPort m_serial;
#endif
    QByteArray m_buffer;
};
