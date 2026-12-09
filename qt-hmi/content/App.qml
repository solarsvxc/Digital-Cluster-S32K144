import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import HmiTheme
import HmiTelemetry
import "components"

Window {
    id: appWindow

    width: 1280
    height: 760
    visible: true
    visibility: (typeof startFullscreen !== "undefined" && startFullscreen)
                ? Window.FullScreen
                : Window.Windowed
    color: Theme.cockpitVoid
    title: "Automotive HMI — Digital Instrument Cluster (Qt 6)"

    property bool blinkOn: true
    property real demoPhase: 0
    readonly property bool useCanBridge: (Qt.platform.os === "linux" || typeof serialBridge === "undefined" || serialBridge === null) &&
                                         (typeof canBridge !== "undefined" && canBridge !== null)

    // Synchronized 1.5Hz turn/hazard blinker clock
    Timer {
        interval: 333
        repeat: true
        running: TelemetryStore.turnLeft || TelemetryStore.turnRight || TelemetryStore.hazardLight
        onTriggered: appWindow.blinkOn = !appWindow.blinkOn
        onRunningChanged: {
            if (!running) appWindow.blinkOn = true
        }
    }

    // Smooth Auto-Drive Demo loop
    Timer {
        interval: 120
        repeat: true
        running: TelemetryStore.autoDrive
        onRunningChanged: {
            if (running) {
                TelemetryStore.gearPosition = "D"
                TelemetryStore.parkingBrake = false
            }
        }
        onTriggered: {
            appWindow.demoPhase += 0.08
            var targetSpeed = Math.max(0, Math.round(72 + Math.sin(appWindow.demoPhase) * 44))
            var targetRpm = Math.round(1350 + targetSpeed * 28 + Math.cos(appWindow.demoPhase * 1.6) * 260)
            TelemetryStore.gearPosition = "D"
            TelemetryStore.parkingBrake = false
            TelemetryStore.speedSim = targetSpeed
            TelemetryStore.rpmSim = Math.min(7600, Math.max(850, targetRpm))
            TelemetryStore.fuelSim = Math.max(4, TelemetryStore.fuelSim - 0.03)
        }
    }

    // Linux SocketCAN bridge (Raspberry Pi 4 MCP2515 <-> S32K144 FlexCAN0)
    Connections {
        target: typeof canBridge !== "undefined" ? canBridge : null
        ignoreUnknownSignals: true

        function onTelemetryPatched(patch) {
            TelemetryStore.applyPatch(patch)
        }
        function onStatusChanged(status, message, linkAlive) {
            TelemetryStore.serialStatus = status
            TelemetryStore.serialMessage = message
            TelemetryStore.canConnected = (status === "connected")
            TelemetryStore.canLinkAlive = linkAlive
        }
    }

    // Optional C++ QSerialPort bridge hook (desktop/legacy UART JSON)
    Connections {
        target: typeof serialBridge !== "undefined" ? serialBridge : null
        ignoreUnknownSignals: true

        function onTelemetryLineReceived(line) {
            TelemetryStore.applyJsonLine(line)
        }
        function onStatusChanged(status, message) {
            if (!appWindow.useCanBridge) {
                TelemetryStore.serialStatus = status
                TelemetryStore.serialMessage = message
            }
        }
    }

    // Keyboard shortcuts matching web version + F11 fullscreen for RPi 4
    Shortcut { sequence: "1"; onActivated: TelemetryStore.selectGear("P") }
    Shortcut { sequence: "2"; onActivated: TelemetryStore.selectGear("R") }
    Shortcut { sequence: "3"; onActivated: TelemetryStore.selectGear("N") }
    Shortcut { sequence: "4"; onActivated: TelemetryStore.selectGear("D") }
    Shortcut {
        sequence: "B"
        onActivated: {
            TelemetryStore.autoDrive = false
            TelemetryStore.parkingBrake = !TelemetryStore.parkingBrake
        }
    }
    Shortcut {
        sequence: "["
        onActivated: {
            TelemetryStore.turnLeft = !TelemetryStore.turnLeft
            if (TelemetryStore.turnLeft) TelemetryStore.turnRight = false
        }
    }
    Shortcut {
        sequence: "]"
        onActivated: {
            TelemetryStore.turnRight = !TelemetryStore.turnRight
            if (TelemetryStore.turnRight) TelemetryStore.turnLeft = false
        }
    }
    Shortcut { sequence: "H"; onActivated: TelemetryStore.hazardLight = !TelemetryStore.hazardLight }
    Shortcut {
        sequence: "F11"
        onActivated: appWindow.visibility = (appWindow.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen)
    }

    // Proportional 1440x856 stage so 800x480 / 1024x600 / 1280x720 / 1920x1080 screens never clip
    Item {
        id: designStage
        width: 1440
        height: 856
        anchors.centerIn: parent
        scale: Math.min(appWindow.width / 1440.0, appWindow.height / 856.0)

        ColumnLayout {
            id: shellCol
            anchors.fill: parent
            anchors.margins: 20
            spacing: 14

            // Top Meta Strip
            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Row {
                    spacing: 10
                    Rectangle {
                        width: 8; height: 8; radius: 4
                        anchors.verticalCenter: parent.verticalCenter
                        color: {
                            if (TelemetryStore.serialStatus === "error") return Theme.isoCrimson
                            if (TelemetryStore.serialStatus === "connected") {
                                if (appWindow.useCanBridge && !TelemetryStore.canLinkAlive) return Theme.isoAmber
                                return Theme.isoEmerald
                            }
                            return Theme.telemetryCyan
                        }
                    }
                    Text {
                        font.family: Theme.fontSans
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        color: Theme.primaryReadout
                        text: "HMI Automotive Cluster"
                    }
                    Text {
                        font.family: Theme.fontSans
                        font.pixelSize: 13
                        color: Theme.secondaryReadout
                        text: TelemetryStore.serialMessage
                    }
                }

                Item { Layout.fillWidth: true }

                // Auto-Drive Button
                Rectangle {
                    implicitWidth: autoTxt.implicitWidth + 24
                    implicitHeight: 32
                    radius: Theme.pillRadius
                    color: TelemetryStore.autoDrive ? Theme.telemetryCyanDim : Theme.instrumentSlate
                    border.width: 1
                    border.color: (TelemetryStore.autoDrive || autoArea.containsMouse) ? Theme.telemetryCyan : Theme.hairlineBezel

                    Text {
                        id: autoTxt
                        anchors.centerIn: parent
                        font.family: Theme.fontSans
                        font.pixelSize: 13
                        font.weight: Font.Medium
                        color: TelemetryStore.autoDrive ? Theme.telemetryCyan : Theme.primaryReadout
                        text: TelemetryStore.autoDrive ? "Dừng chạy thử" : "Chạy thử tự động"
                    }

                    MouseArea {
                        id: autoArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: TelemetryStore.autoDrive = !TelemetryStore.autoDrive
                    }
                }

                // S32K144 CAN (RPi 4 SocketCAN) / Legacy UART Connect Button
                Rectangle {
                    implicitWidth: linkTxt.implicitWidth + 24
                    implicitHeight: 32
                    radius: Theme.pillRadius
                    color: TelemetryStore.serialStatus === "connected" ? Theme.telemetryCyanDim : Theme.instrumentSlate
                    border.width: 1
                    border.color: (TelemetryStore.serialStatus === "connected" || linkArea.containsMouse) ? Theme.telemetryCyan : Theme.hairlineBezel

                    Text {
                        id: linkTxt
                        anchors.centerIn: parent
                        font.family: Theme.fontSans
                        font.pixelSize: 13
                        font.weight: Font.Medium
                        color: TelemetryStore.serialStatus === "connected" ? Theme.telemetryCyan : Theme.primaryReadout
                        text: {
                            if (appWindow.useCanBridge) {
                                var iface = canBridge.interfaceName
                                return TelemetryStore.serialStatus === "connected"
                                       ? ("Ngắt CAN (" + iface + ")")
                                       : ("Kết nối CAN (" + iface + ")")
                            }
                            return TelemetryStore.serialStatus === "connected" ? "Ngắt UART S32K144" : "Kết nối S32K144 UART"
                        }
                    }

                    MouseArea {
                        id: linkArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (appWindow.useCanBridge) {
                                TelemetryStore.autoDrive = false
                                canBridge.toggleConnection()
                            } else if (typeof serialBridge !== "undefined" && serialBridge !== null) {
                                TelemetryStore.autoDrive = false
                                serialBridge.toggleConnection()
                            } else {
                                TelemetryStore.serialMessage = "Chạy bản CMake/C++ để mở SocketCAN hoặc UART thực (Qt Design Studio Preview)"
                            }
                        }
                    }
                }
            }

            // Main Seamless Cockpit Bezel
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: Theme.bezelRadius
                color: Theme.instrumentSlate
                border.width: 1
                border.color: Theme.hairlineBezel
                clip: true

                ColumnLayout {
                    id: bezelCol
                    anchors.fill: parent
                    spacing: 0

                    TelltaleBar {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 78
                        blinkOn: appWindow.blinkOn
                    }

                    AlertBanner {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 52
                    }

                    // 2-Column Cockpit Grid (1 : 1.48 ratio)
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 0

                        PowertrainZone {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 100
                        }

                        // Vertical Hairline Divider
                        Rectangle {
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            color: Theme.hairlineBezel
                        }

                        DriveTPMSZone {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 148
                        }
                    }
                }
            }
        }
    }
}
