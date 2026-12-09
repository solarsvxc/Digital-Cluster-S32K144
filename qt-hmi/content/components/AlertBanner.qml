import QtQuick
import QtQuick.Layouts
import HmiTheme
import HmiTelemetry

Rectangle {
    id: root

    readonly property var currentAlert: TelemetryStore.visibleAlerts.length > 0
                                        ? TelemetryStore.visibleAlerts[TelemetryStore.activeAlertIndex % TelemetryStore.visibleAlerts.length]
                                        : null
    readonly property string severity: currentAlert ? currentAlert.severity : "calm"

    implicitHeight: 52
    color: {
        if (severity === "critical") return "#33ef4444"
        if (severity === "warning") return "#28f59e0b"
        if (severity === "info") return "#2438bdf8"
        return Theme.alertCalmBg
    }

    // Bottom status divider with subtle pulse for P1 Critical
    Rectangle {
        id: bottomDivider
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root.severity === "critical" ? 2 : 1
        color: {
            if (root.severity === "critical") return Theme.isoCrimson
            if (root.severity === "warning") return Theme.isoAmber
            if (root.severity === "info") return Theme.telemetryCyan
            return Theme.hairlineBezel
        }

        SequentialAnimation on opacity {
            running: root.severity === "critical"
            loops: Animation.Infinite
            NumberAnimation { to: 0.35; duration: 750; easing.type: Easing.InOutSine }
            NumberAnimation { to: 1.0; duration: 750; easing.type: Easing.InOutSine }
        }
    }

    function accentTextColor() {
        if (severity === "critical") return Theme.isoCrimsonLight
        if (severity === "warning") return Theme.isoAmberLight
        if (severity === "info") return Theme.telemetryCyanLight
        return Theme.primaryReadout
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 22
        anchors.rightMargin: 22
        spacing: 12

        // Active Alert View
        RowLayout {
            visible: root.currentAlert !== null
            Layout.fillWidth: true
            spacing: 12

            // Priority Pill
            Rectangle {
                implicitWidth: priorityLabel.implicitWidth + 16
                implicitHeight: 24
                radius: 4
                color: "transparent"
                border.width: 1
                border.color: root.accentTextColor()

                Text {
                    id: priorityLabel
                    anchors.centerIn: parent
                    font.family: Theme.fontMono
                    font.pixelSize: 12
                    font.bold: true
                    color: root.accentTextColor()
                    text: root.severity === "critical"
                          ? "P1 Khẩn cấp"
                          : (root.severity === "warning" ? "P2 Cảnh báo" : "P3 Thông tin")
                }
            }

            IsoIcon {
                iconName: "alertTriangle"
                size: 18
                color: root.accentTextColor()
            }

            Text {
                font.family: Theme.fontSans
                font.pixelSize: 15
                font.weight: Font.DemiBold
                color: root.accentTextColor()
                text: root.currentAlert ? root.currentAlert.title : ""
            }

            Text {
                Layout.fillWidth: true
                elide: Text.ElideRight
                font.family: Theme.fontSans
                font.pixelSize: 14
                color: Theme.primaryReadout
                text: root.currentAlert ? root.currentAlert.detail : ""
            }

            // Cycle button when multiple alerts exist
            Rectangle {
                visible: TelemetryStore.visibleAlerts.length > 1
                implicitWidth: cycleText.implicitWidth + 18
                implicitHeight: 28
                radius: 5
                color: "#14f8fafc"
                border.width: 1
                border.color: cycleArea.containsMouse ? Theme.primaryReadout : Theme.hairlineBezel

                Text {
                    id: cycleText
                    anchors.centerIn: parent
                    font.family: Theme.fontSans
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    color: Theme.primaryReadout
                    text: "Xem tiếp (" + ((TelemetryStore.activeAlertIndex % Math.max(1, TelemetryStore.visibleAlerts.length)) + 1)
                          + "/" + TelemetryStore.visibleAlerts.length + ")"
                }

                MouseArea {
                    id: cycleArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: TelemetryStore.cycleAlert()
                }
            }

            // Acknowledge button (P2/P3) or Lock Note (P1)
            Rectangle {
                visible: root.currentAlert !== null && root.currentAlert.dismissible
                implicitWidth: ackText.implicitWidth + 18
                implicitHeight: 28
                radius: 5
                color: "#14f8fafc"
                border.width: 1
                border.color: ackArea.containsMouse ? Theme.primaryReadout : Theme.hairlineBezel

                Text {
                    id: ackText
                    anchors.centerIn: parent
                    font.family: Theme.fontSans
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    color: Theme.primaryReadout
                    text: "Xác nhận"
                }

                MouseArea {
                    id: ackArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (root.currentAlert) TelemetryStore.acknowledgeAlert(root.currentAlert.id)
                    }
                }
            }

            // P1 Buzzer ACK button over CAN (0x200 CMD_ACK_ALERT) + lock note
            Rectangle {
                visible: root.currentAlert !== null && !root.currentAlert.dismissible &&
                         TelemetryStore.canConnected && TelemetryStore.hasUnackedP1 &&
                         typeof canBridge !== "undefined" && canBridge !== null
                implicitWidth: muteTxt.implicitWidth + 18
                implicitHeight: 28
                radius: 5
                color: "#29ef4444"
                border.width: 1
                border.color: muteArea.containsMouse ? Theme.primaryReadout : Theme.isoCrimson

                Text {
                    id: muteTxt
                    anchors.centerIn: parent
                    font.family: Theme.fontSans
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    color: Theme.primaryReadout
                    text: "Tắt còi"
                }

                MouseArea {
                    id: muteArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: canBridge.ackAlerts(0x7F)
                }
            }

            Text {
                visible: root.currentAlert !== null && !root.currentAlert.dismissible &&
                         TelemetryStore.canConnected && !TelemetryStore.hasUnackedP1 && TelemetryStore.alertMask !== 0
                font.family: Theme.fontSans
                font.pixelSize: 12
                font.weight: Font.Medium
                color: Theme.isoAmberLight
                text: "Đã tắt còi"
            }

            Text {
                visible: root.currentAlert !== null && !root.currentAlert.dismissible
                font.family: Theme.fontSans
                font.pixelSize: 12
                color: Theme.isoCrimsonLight
                text: "Khóa đến khi xử lý xong"
            }
        }

        // Calm State View
        RowLayout {
            visible: root.currentAlert === null
            Layout.fillWidth: true

            Row {
                spacing: 8
                Rectangle {
                    width: 8; height: 8; radius: 4
                    anchors.verticalCenter: parent.verticalCenter
                    color: Theme.isoEmerald
                }
                Text {
                    font.family: Theme.fontSans
                    font.pixelSize: 14
                    font.weight: Font.Medium
                    color: Theme.primaryReadout
                    text: "Hệ thống vận hành bình thường"
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                visible: TelemetryStore.acknowledgedCount > 0
                implicitWidth: restoreText.implicitWidth + 18
                implicitHeight: 28
                radius: 5
                color: "#14f8fafc"
                border.width: 1
                border.color: restoreArea.containsMouse ? Theme.primaryReadout : Theme.hairlineBezel

                Text {
                    id: restoreText
                    anchors.centerIn: parent
                    font.family: Theme.fontSans
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    color: Theme.primaryReadout
                    text: "Hiện lại " + TelemetryStore.acknowledgedCount + " cảnh báo đã ẩn"
                }

                MouseArea {
                    id: restoreArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: TelemetryStore.restoreAcknowledged()
                }
            }

            Text {
                visible: TelemetryStore.acknowledgedCount === 0
                font.family: Theme.fontMono
                font.pixelSize: 12
                color: Theme.secondaryReadout
                text: "0 lỗi hoạt động"
            }
        }
    }
}
