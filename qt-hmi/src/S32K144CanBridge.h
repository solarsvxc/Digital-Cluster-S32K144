#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QObject>
#include <QSocketNotifier>
#include <QString>
#include <QTimer>
#include <QVariantMap>
#include <cstdint>

class S32K144CanBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString interfaceName READ interfaceName WRITE setInterfaceName NOTIFY interfaceNameChanged)
    Q_PROPERTY(bool connected READ isConnected NOTIFY statusChanged)
    Q_PROPERTY(bool linkAlive READ isLinkAlive NOTIFY statusChanged)

public:
    explicit S32K144CanBridge(QObject *parent = nullptr);
    ~S32K144CanBridge() override;

    QString interfaceName() const { return m_ifaceName; }
    void setInterfaceName(const QString &ifaceName);

    bool isConnected() const { return m_sockFd >= 0; }
    bool isLinkAlive() const { return m_linkAlive; }

    Q_INVOKABLE void toggleConnection(const QString &ifaceName = QString());
    Q_INVOKABLE void connectInterface(const QString &ifaceName = QString());
    Q_INVOKABLE void disconnectInterface();

    Q_INVOKABLE bool ackAlerts(int ackMask = 0x7F);
    Q_INVOKABLE bool setTxRate(int periodMs);
    Q_INVOKABLE bool setSimOverride(int fieldId, int value);
    Q_INVOKABLE bool clearSimOverrides();
    Q_INVOKABLE bool sendPing();

    void handleFatalReadError(const QString &errorDetail);

signals:
    void interfaceNameChanged();
    void telemetryPatched(const QVariantMap &patch);
    void statusChanged(const QString &status, const QString &message, bool linkAlive);

private slots:
    void handleSocketReadable();
    void checkLinkTimeout();

private:
    void closeSocketQuietly();
    bool sendFrame0x200(const QByteArray &payload);
    void handleDecodedFrame(uint32_t canId, const QByteArray &payload);

    QString m_ifaceName;
    int m_sockFd = -1;
    QSocketNotifier *m_notifier = nullptr;
    QTimer m_watchdogTimer;
    QElapsedTimer m_lastPowertrainTimer;
    bool m_hasPowertrainRx = false;
    bool m_linkAlive = false;
    bool m_hasPrevAlive = false;
    uint8_t m_prevAliveCounter = 0U;
    QElapsedTimer m_aliveChangeTimer;
};
