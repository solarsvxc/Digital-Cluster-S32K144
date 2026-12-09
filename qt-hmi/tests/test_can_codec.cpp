#include <QtTest/QtTest>
#include <QByteArray>
#include <QDirIterator>
#include <QFile>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QVariantMap>

#include "CanClusterCodec.h"
#include "S32K144CanBridge.h"
#include "S32K144SerialBridge.h"

class TestCanCodec : public QObject {
    Q_OBJECT

private slots:
    void testDecode0x100Powertrain() {
        // speed_x10 = 1085 (0x043D -> 3D 04), rpm = 2650 (0x0A5A -> 5A 0A),
        // coolant = 92 + 40 = 132 (0x84), fuel = 64 (0x40), batt = 141 (0x8D),
        // alive = 0xA, gear = D (3) -> 0xA3
        const QByteArray payload = QByteArray::fromHex("3D045A0A84408DA3");
        const DecodedCanFrame frame = CanClusterCodec::decodeFrame(0x100U, payload);
        QVERIFY(frame.valid);
        QCOMPARE(frame.canId, 0x100U);
        QVERIFY(frame.hasAliveCounter);
        QCOMPARE(frame.aliveCounter, uint8_t(10));
        QCOMPARE(frame.patch.value("speed_sim").toDouble(), 108.5);
        QCOMPARE(frame.patch.value("rpm_sim").toInt(), 2650);
        QCOMPARE(frame.patch.value("coolant_temp_sim").toInt(), 92);
        QCOMPARE(frame.patch.value("fuel_sim").toInt(), 64);
        QCOMPARE(frame.patch.value("batteries").toDouble(), 14.1);
        QCOMPARE(frame.patch.value("gear_position").toString(), QStringLiteral("D"));

        // Finding #3: battery_x10 = 152 (0x98 -> 15.2V) must NOT exceed 15.2 threshold in IEEE-754
        const DecodedCanFrame boundary152 = CanClusterCodec::decodeFrame(
            0x100U, QByteArray::fromHex("0000000080409800"));
        QVERIFY(boundary152.valid);
        QVERIFY2(!(boundary152.patch.value("batteries").toDouble() > 15.2),
                 "152 (15.2V) must not exceed 15.2 upper P1 threshold");
    }

    void testDecode0x101TelltalesDoorsAndMasks() {
        // B0 = 0x3D (TL=1, TR=0, HAZ=1, EPB=1, SB=1, DOOR=1)
        // B1 = 0x05 (FL=1, FR=0, RL=1, RR=0)
        // B2 = 0x55 (alert_mask), B3 = 0x11 (ack_mask)
        const QByteArray payload = QByteArray::fromHex("3D05551100000000");
        const DecodedCanFrame frame = CanClusterCodec::decodeFrame(0x101U, payload);
        QVERIFY(frame.valid);
        QCOMPARE(frame.patch.value("turn_left").toBool(), true);
        QCOMPARE(frame.patch.value("turn_right").toBool(), false);
        QCOMPARE(frame.patch.value("hazard_light").toBool(), true);
        QCOMPARE(frame.patch.value("parking_brake").toBool(), true);
        QCOMPARE(frame.patch.value("seat_belt_alert").toBool(), true);
        QCOMPARE(frame.patch.value("door_alert").toBool(), true);
        QCOMPARE(frame.patch.value("door_fl").toBool(), true);
        QCOMPARE(frame.patch.value("door_fr").toBool(), false);
        QCOMPARE(frame.patch.value("door_rl").toBool(), true);
        QCOMPARE(frame.patch.value("door_rr").toBool(), false);
        QCOMPARE(frame.patch.value("alert_mask").toInt(), 0x55);
        QCOMPARE(frame.patch.value("ack_mask").toInt(), 0x11);
    }

    void testDecode0x102Tpms() {
        // 66 (33.0), 66 (33.0), 42 (21.0), 64 (32.0)
        const QByteArray payload = QByteArray::fromHex("42422A4020000000");
        const DecodedCanFrame frame = CanClusterCodec::decodeFrame(0x102U, payload);
        QVERIFY(frame.valid);
        QCOMPARE(frame.patch.value("tpms_fl").toDouble(), 33.0);
        QCOMPARE(frame.patch.value("tpms_fr").toDouble(), 33.0);
        QCOMPARE(frame.patch.value("tpms_rl").toDouble(), 21.0);
        QCOMPARE(frame.patch.value("tpms_rr").toDouble(), 32.0);
    }

    void testRejectShortOrUnknownFrames() {
        QVERIFY(!CanClusterCodec::decodeFrame(0x100U, QByteArray::fromHex("010203")).valid);
        QVERIFY(!CanClusterCodec::decodeFrame(0x199U, QByteArray(8, 0)).valid);
    }

    void testEncode0x200Commands() {
        QCOMPARE(CanClusterCodec::encodeAckAlert(0x7FU), QByteArray::fromHex("017F000000000000"));
        QCOMPARE(CanClusterCodec::encodeSetRate(5U), QByteArray::fromHex("0214000000000000"));    // clamp 20
        QCOMPARE(CanClusterCodec::encodeSetRate(2000U), QByteArray::fromHex("02E8030000000000")); // clamp 1000
        QCOMPARE(CanClusterCodec::encodeSetSim(0x03U, 42U), QByteArray::fromHex("03032A0000000000"));
        QCOMPARE(CanClusterCodec::encodeClearSim(), QByteArray::fromHex("03FF000000000000"));
        QCOMPARE(CanClusterCodec::encodePing(), QByteArray::fromHex("0400000000000000"));
    }

    void testSerialBridgeCapsRunawayBufferAt4096Bytes() {
        S32K144SerialBridge bridge;
        int linesReceived = 0;
        QString lastLine;
        QObject::connect(&bridge, &S32K144SerialBridge::telemetryLineReceived,
                         this, [&](const QString &line) {
            linesReceived++;
            lastLine = line;
        });

        // Feed 5000 bytes without newline -> must not grow unboundedly past 4096 bytes
        bridge.processIncomingBytes(QByteArray(5000, 'X'));
        QVERIFY(bridge.bufferedByteCount() <= 4096);
        QCOMPARE(linesReceived, 0);

        // Subsequent valid newline-terminated JSON still decodes cleanly
        bridge.processIncomingBytes(QByteArray("{\"speed_sim\":88}\n"));
        QCOMPARE(linesReceived, 1);
        QCOMPARE(lastLine, QStringLiteral("{\"speed_sim\":88}"));
        QCOMPARE(bridge.bufferedByteCount(), 0);
    }

    void testQrcQmlLoadsCleanlyWithZeroErrors() {
        QQmlEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/imports"));
        engine.addImportPath(QStringLiteral("qrc:/content"));

        S32K144CanBridge canBridge;
        engine.rootContext()->setContextProperty(QStringLiteral("canBridge"), &canBridge);
        engine.rootContext()->setContextProperty(QStringLiteral("serialBridge"), QVariant::fromValue(nullptr));
        engine.rootContext()->setContextProperty(QStringLiteral("startFullscreen"), false);

        QQmlComponent comp(&engine, QUrl(QStringLiteral("qrc:/content/App.qml")));
        QVERIFY2(!comp.isError(), qPrintable(comp.errorString()));

        QScopedPointer<QObject> rootObj(comp.create());
        QVERIFY2(!rootObj.isNull(), qPrintable(comp.errorString()));
    }

    void testNoQt66OnlyQmlPropertiesForRpiBookworm() {
        // Raspberry Pi OS Bookworm ships Qt 6.4.2; font.features was added in Qt 6.6
        QDirIterator it(QStringLiteral(":/"), QStringList() << QStringLiteral("*.qml"),
                        QDir::Files, QDirIterator::Subdirectories);
        int scannedFiles = 0;
        while (it.hasNext()) {
            const QString path = it.next();
            QFile f(path);
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QByteArray content = f.readAll();
            scannedFiles++;
            QVERIFY2(!content.contains("font.features"),
                     qPrintable(QStringLiteral("Qt 6.6+ font.features found in %1").arg(path)));
        }
        QVERIFY(scannedFiles >= 7);
    }

    void testCanBridgeAbortWithErrorPreservesErrorStatus() {
        S32K144CanBridge canBridge;
        QString lastStatus;
        QString lastMsg;
        QObject::connect(&canBridge, &S32K144CanBridge::statusChanged,
                         this, [&](const QString &st, const QString &msg, bool) {
            lastStatus = st;
            lastMsg = msg;
        });
        canBridge.handleFatalReadError(QStringLiteral("ENETDOWN"));
        QCOMPARE(lastStatus, QStringLiteral("error"));
        QVERIFY(lastMsg.contains(QStringLiteral("ENETDOWN")));
        QVERIFY(!canBridge.isConnected());
    }
};

QTEST_MAIN(TestCanCodec)
#include "test_can_codec.moc"
