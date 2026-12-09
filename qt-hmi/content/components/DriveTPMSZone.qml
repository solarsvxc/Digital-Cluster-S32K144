import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
import HmiTheme
import HmiTelemetry

Item {
    id: root

    implicitWidth: 780
    implicitHeight: 642
    clip: true

    readonly property real speedClamped: Math.min(240, Math.max(0, TelemetryStore.speedSim))
    readonly property real speedT: Math.round(speedClamped) / 240.0

    // Exact de Casteljau subdivision for quadratic Bezier P0(20,46), P1(170,-8), P2(320,46)
    readonly property real activeCtrlX: (1 - speedT) * 20 + speedT * 170
    readonly property real activeCtrlY: (1 - speedT) * 46 + speedT * (-8)
    readonly property real activeEndX: (1 - speedT) * (1 - speedT) * 20 + 2 * (1 - speedT) * speedT * 170 + speedT * speedT * 320
    readonly property real activeEndY: (1 - speedT) * (1 - speedT) * 46 + 2 * (1 - speedT) * speedT * (-8) + speedT * speedT * 46

    readonly property string flStatus: TelemetryStore.getTireStatus(TelemetryStore.tpmsFL)
    readonly property string frStatus: TelemetryStore.getTireStatus(TelemetryStore.tpmsFR)
    readonly property string rlStatus: TelemetryStore.getTireStatus(TelemetryStore.tpmsRL)
    readonly property string rrStatus: TelemetryStore.getTireStatus(TelemetryStore.tpmsRR)

    readonly property color doorAlertColor: TelemetryStore.doorDanger ? Theme.isoCrimson : Theme.isoAmber
    readonly property color doorWedgeColor: TelemetryStore.doorDanger ? "#38ef4444" : "#38f59e0b"

    function tireStroke(st) {
        if (st === "critical") return Theme.isoCrimson
        if (st === "warning") return Theme.isoAmber
        return Theme.telemetryCyan
    }

    function tireFill(st) {
        if (st === "critical") return "#61ef4444"
        if (st === "warning") return "#57f59e0b"
        return Theme.telemetryCyanDim
    }

    function cardBg(st) {
        if (st === "critical") return Theme.isoCrimsonTileBg
        if (st === "warning") return Theme.isoAmberTileBg
        return Theme.instrumentRecess
    }

    function cardBorder(st) {
        if (st === "critical") return Theme.isoCrimson
        if (st === "warning") return Theme.isoAmber
        return Theme.hairlineBezel
    }

    function cardValueColor(st) {
        if (st === "critical") return Theme.isoCrimson
        if (st === "warning") return Theme.isoAmber
        return Theme.primaryReadout
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        // 1. TOP: Elevated Speedometer Hero (centered across full zone width)
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: speedHeroCol.implicitHeight

            ColumnLayout {
                id: speedHeroCol
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 2

                Shape {
                    Layout.preferredWidth: 340
                    Layout.preferredHeight: 52
                    Layout.alignment: Qt.AlignHCenter

                    // Base speed horizon arc
                    ShapePath {
                        fillColor: "transparent"
                        strokeColor: Theme.gaugeTrack
                        strokeWidth: 7
                        capStyle: ShapePath.RoundCap
                        startX: 20; startY: 46
                        PathQuad { controlX: 170; controlY: -8; x: 320; y: 46 }
                    }

                    // Active speed sweep (hidden at 0 km/h)
                    ShapePath {
                        fillColor: "transparent"
                        strokeColor: root.speedClamped > 0
                                     ? (root.speedClamped >= 160 ? Theme.isoAmber : Theme.telemetryCyan)
                                     : "transparent"
                        strokeWidth: 7
                        capStyle: ShapePath.RoundCap
                        startX: 20; startY: 46
                        PathQuad {
                            controlX: root.activeCtrlX
                            controlY: root.activeCtrlY
                            x: root.activeEndX
                            y: root.activeEndY
                        }
                    }
                }

                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 10

                    Text {
                        id: speedDigits
                        Layout.alignment: Qt.AlignBaseline
                        font.family: Theme.fontMono
                        font.pixelSize: 76
                        font.bold: true
                        font.letterSpacing: -2.5
                        color: Theme.primaryReadout
                        text: Math.round(root.speedClamped).toString()
                    }

                    Text {
                        Layout.alignment: Qt.AlignBaseline
                        font.family: Theme.fontSans
                        font.pixelSize: 16
                        font.weight: Font.Medium
                        color: Theme.secondaryReadout
                        text: "km/h"
                    }
                }
            }
        }

        // Subtle divider
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.hairlineSubtle
        }

        // 2. MIDDLE: TPMS Header + 4-Tire Cards + Enlarged 216x336 Car Silhouette
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            // TPMS Header Row
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    font.family: Theme.fontSans
                    font.pixelSize: 14
                    font.weight: Font.Medium
                    color: Theme.secondaryReadout
                    text: "Áp suất 4 lốp (TPMS)"
                }

                Rectangle {
                    implicitWidth: tpmsBadgeTxt.implicitWidth + 16
                    implicitHeight: 24
                    radius: 4
                    color: TelemetryStore.worstTireStatus === "critical"
                           ? Theme.isoCrimsonBg
                           : (TelemetryStore.worstTireStatus === "warning" ? Theme.isoAmberBg : Theme.instrumentRecess)
                    border.width: 1
                    border.color: TelemetryStore.worstTireStatus === "critical"
                                  ? Theme.isoCrimson
                                  : (TelemetryStore.worstTireStatus === "warning" ? Theme.isoAmber : Theme.hairlineBezel)

                    Text {
                        id: tpmsBadgeTxt
                        anchors.centerIn: parent
                        font.family: Theme.fontSans
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        color: TelemetryStore.worstTireStatus === "critical"
                               ? Theme.isoCrimsonLight
                               : (TelemetryStore.worstTireStatus === "warning" ? Theme.isoAmberLight : Theme.secondaryReadout)
                        text: TelemetryStore.worstTireStatus === "critical"
                              ? "Nguy hiểm"
                              : (TelemetryStore.worstTireStatus === "warning" ? "Cần kiểm tra" : "Chuẩn 30–36 PSI")
                    }
                }

                Item { Layout.fillWidth: true }

                // Door OK / Open Status Pill
                Rectangle {
                    implicitWidth: doorPillTxt.implicitWidth + 18
                    implicitHeight: 24
                    radius: 4
                    color: TelemetryStore.anyDoorOpen
                           ? (TelemetryStore.doorDanger ? Theme.isoCrimsonBg : Theme.isoAmberBg)
                           : Theme.isoEmeraldBg
                    border.width: 1
                    border.color: TelemetryStore.anyDoorOpen
                                  ? (TelemetryStore.doorDanger ? Theme.isoCrimson : Theme.isoAmber)
                                  : Theme.isoEmerald

                    Text {
                        id: doorPillTxt
                        anchors.centerIn: parent
                        font.family: Theme.fontSans
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        color: TelemetryStore.anyDoorOpen
                               ? (TelemetryStore.doorDanger ? Theme.isoCrimsonLight : Theme.isoAmberLight)
                               : Theme.isoEmeraldLight
                        text: TelemetryStore.anyDoorOpen
                              ? ("Cửa mở: " + TelemetryStore.openDoorListText())
                              : "Cửa: OK"
                    }
                }

                // PSI / BAR Unit Toggle
                Rectangle {
                    implicitWidth: 82
                    implicitHeight: 26
                    radius: 6
                    color: Theme.instrumentRecess
                    border.width: 1
                    border.color: Theme.hairlineBezel
                    clip: true

                    RowLayout {
                        anchors.fill: parent
                        spacing: 0

                        Repeater {
                            model: ["PSI", "BAR"]
                            delegate: Rectangle {
                                required property string modelData
                                readonly property bool active: TelemetryStore.pressureUnit === modelData
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                color: active ? Theme.telemetryCyanDim : "transparent"

                                Text {
                                    anchors.centerIn: parent
                                    font.family: Theme.fontSans
                                    font.pixelSize: 12
                                    font.weight: Font.DemiBold
                                    color: active ? Theme.telemetryCyan : Theme.mutedLabel
                                    text: modelData
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: TelemetryStore.pressureUnit = modelData
                                }
                            }
                        }
                    }
                }
            }

            // 3-Column TPMS + Enlarged 216x336 Car Chassis Stage
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 16

                // Left Tires (FL & RL)
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 272
                    Layout.alignment: Qt.AlignVCenter

                    // FL Card
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 86
                        implicitHeight: 86
                        radius: Theme.tileRadius
                        color: root.cardBg(root.flStatus)
                        border.width: 1
                        border.color: root.cardBorder(root.flStatus)

                        Column {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 2
                            Text { font.family: Theme.fontSans; font.pixelSize: 12; font.weight: Font.DemiBold; color: Theme.secondaryReadout; text: "Trước trái (FL)" }
                            Text {
                                font.family: Theme.fontMono; font.pixelSize: 22; font.bold: true
                                color: root.cardValueColor(root.flStatus)
                                text: TelemetryStore.formatPressure(TelemetryStore.tpmsFL, TelemetryStore.pressureUnit)
                            }
                            Text { font.family: Theme.fontMono; font.pixelSize: 11; color: Theme.mutedLabel; text: TelemetryStore.pressureUnit }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    // RL Card
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 86
                        implicitHeight: 86
                        radius: Theme.tileRadius
                        color: root.cardBg(root.rlStatus)
                        border.width: 1
                        border.color: root.cardBorder(root.rlStatus)

                        Column {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 2
                            Text { font.family: Theme.fontSans; font.pixelSize: 12; font.weight: Font.DemiBold; color: Theme.secondaryReadout; text: "Sau trái (RL)" }
                            Text {
                                font.family: Theme.fontMono; font.pixelSize: 22; font.bold: true
                                color: root.cardValueColor(root.rlStatus)
                                text: TelemetryStore.formatPressure(TelemetryStore.tpmsRL, TelemetryStore.pressureUnit)
                            }
                            Text { font.family: Theme.fontMono; font.pixelSize: 11; color: Theme.mutedLabel; text: TelemetryStore.pressureUnit }
                        }
                    }
                }

                // Center Enlarged 216x336 Top-Down Car Chassis (scaled from 140x250 viewBox)
                Item {
                    Layout.preferredWidth: 216
                    Layout.preferredHeight: 336
                    Layout.alignment: Qt.AlignVCenter

                    Item {
                        width: 140
                        height: 250
                        anchors.centerIn: parent
                        scale: 336.0 / 250.0

                        Shape {
                            anchors.fill: parent

                            // Axles
                            ShapePath {
                                fillColor: "transparent"; strokeColor: Theme.hairlineBezel; strokeWidth: 2
                                PathSvg { path: "M 28 62 L 112 62 M 28 188 L 112 188" }
                            }
                            ShapePath {
                                fillColor: "transparent"; strokeColor: "#162032"; strokeWidth: 2
                                strokeStyle: ShapePath.DashLine; dashPattern: [4, 4]
                                PathSvg { path: "M 70 62 L 70 188" }
                            }

                            // Vehicle Body
                            ShapePath {
                                fillColor: "#0b111c"; strokeColor: "#334155"; strokeWidth: 2
                                PathSvg { path: "M 46 22 C 55 13 85 13 94 22 L 102 44 C 106 58 106 188 102 204 L 94 228 C 85 236 55 236 46 228 L 38 204 C 34 188 34 58 38 44 Z" }
                            }

                            // Windshield & Rear Window
                            ShapePath {
                                fillColor: "#132033"; strokeColor: "#2a3b55"; strokeWidth: 1.2
                                PathSvg { path: "M 47 68 Q 70 57 93 68 L 89 92 Q 70 86 51 92 Z M 52 162 Q 70 168 88 162 L 91 186 Q 70 194 49 186 Z" }
                            }

                            // Roof Cabin
                            ShapePath {
                                fillColor: "#0e1624"; strokeColor: Theme.hairlineBezel; strokeWidth: 1.2
                                PathSvg { path: "M 57 94 L 83 94 A 6 6 0 0 1 89 100 L 89 154 A 6 6 0 0 1 83 160 L 57 160 A 6 6 0 0 1 51 154 L 51 100 A 6 6 0 0 1 57 94 Z" }
                            }

                            // FL Tire
                            ShapePath {
                                fillColor: root.tireFill(root.flStatus); strokeColor: root.tireStroke(root.flStatus); strokeWidth: 2
                                PathSvg { path: "M 21 42 L 27 42 A 4 4 0 0 1 31 46 L 31 78 A 4 4 0 0 1 27 82 L 21 82 A 4 4 0 0 1 17 78 L 17 46 A 4 4 0 0 1 21 42 Z" }
                            }
                            // FR Tire
                            ShapePath {
                                fillColor: root.tireFill(root.frStatus); strokeColor: root.tireStroke(root.frStatus); strokeWidth: 2
                                PathSvg { path: "M 113 42 L 119 42 A 4 4 0 0 1 123 46 L 123 78 A 4 4 0 0 1 119 82 L 113 82 A 4 4 0 0 1 109 78 L 109 46 A 4 4 0 0 1 113 42 Z" }
                            }
                            // RL Tire
                            ShapePath {
                                fillColor: root.tireFill(root.rlStatus); strokeColor: root.tireStroke(root.rlStatus); strokeWidth: 2
                                PathSvg { path: "M 21 168 L 27 168 A 4 4 0 0 1 31 172 L 31 204 A 4 4 0 0 1 27 208 L 21 208 A 4 4 0 0 1 17 204 L 17 172 A 4 4 0 0 1 21 168 Z" }
                            }
                            // RR Tire
                            ShapePath {
                                fillColor: root.tireFill(root.rrStatus); strokeColor: root.tireStroke(root.rrStatus); strokeWidth: 2
                                PathSvg { path: "M 113 168 L 119 168 A 4 4 0 0 1 123 172 L 123 204 A 4 4 0 0 1 119 208 L 113 208 A 4 4 0 0 1 109 204 L 109 172 A 4 4 0 0 1 113 168 Z" }
                            }

                            // 4-Door Status: Closed emerald bars vs Open angled wedges
                            // FL Door
                            ShapePath {
                                fillColor: TelemetryStore.showDoorFL ? root.doorWedgeColor : "transparent"
                                strokeColor: "transparent"
                                PathSvg { path: TelemetryStore.showDoorFL ? "M 35 88 L 15 114 L 35 118 Z" : "" }
                            }
                            ShapePath {
                                fillColor: "transparent"
                                strokeColor: TelemetryStore.showDoorFL ? root.doorAlertColor : Theme.isoEmerald
                                strokeWidth: TelemetryStore.showDoorFL ? 3.2 : 3.0
                                capStyle: ShapePath.RoundCap
                                PathSvg { path: TelemetryStore.showDoorFL ? "M 35 88 L 15 114" : "M 34 90 L 34 118" }
                            }

                            // FR Door
                            ShapePath {
                                fillColor: TelemetryStore.doorFR ? root.doorWedgeColor : "transparent"
                                strokeColor: "transparent"
                                PathSvg { path: TelemetryStore.doorFR ? "M 105 88 L 125 114 L 105 118 Z" : "" }
                            }
                            ShapePath {
                                fillColor: "transparent"
                                strokeColor: TelemetryStore.doorFR ? root.doorAlertColor : Theme.isoEmerald
                                strokeWidth: TelemetryStore.doorFR ? 3.2 : 3.0
                                capStyle: ShapePath.RoundCap
                                PathSvg { path: TelemetryStore.doorFR ? "M 105 88 L 125 114" : "M 106 90 L 106 118" }
                            }

                            // RL Door
                            ShapePath {
                                fillColor: TelemetryStore.doorRL ? root.doorWedgeColor : "transparent"
                                strokeColor: "transparent"
                                PathSvg { path: TelemetryStore.doorRL ? "M 35 128 L 15 154 L 35 158 Z" : "" }
                            }
                            ShapePath {
                                fillColor: "transparent"
                                strokeColor: TelemetryStore.doorRL ? root.doorAlertColor : Theme.isoEmerald
                                strokeWidth: TelemetryStore.doorRL ? 3.2 : 3.0
                                capStyle: ShapePath.RoundCap
                                PathSvg { path: TelemetryStore.doorRL ? "M 35 128 L 15 154" : "M 34 130 L 34 158" }
                            }

                            // RR Door
                            ShapePath {
                                fillColor: TelemetryStore.doorRR ? root.doorWedgeColor : "transparent"
                                strokeColor: "transparent"
                                PathSvg { path: TelemetryStore.doorRR ? "M 105 128 L 125 154 L 105 158 Z" : "" }
                            }
                            ShapePath {
                                fillColor: "transparent"
                                strokeColor: TelemetryStore.doorRR ? root.doorAlertColor : Theme.isoEmerald
                                strokeWidth: TelemetryStore.doorRR ? 3.2 : 3.0
                                capStyle: ShapePath.RoundCap
                                PathSvg { path: TelemetryStore.doorRR ? "M 105 128 L 125 154" : "M 106 130 L 106 158" }
                            }
                        }

                        // Center Cabin OK / OPEN Label
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 120
                            font.family: Theme.fontMono
                            font.pixelSize: 11
                            font.bold: true
                            font.letterSpacing: 0.5
                            color: TelemetryStore.anyDoorOpen ? root.doorAlertColor : Theme.isoEmerald
                            text: TelemetryStore.anyDoorOpen ? "OPEN" : "OK"
                        }
                    }
                }

                // Right Tires (FR & RR)
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 272
                    Layout.alignment: Qt.AlignVCenter

                    // FR Card
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 86
                        implicitHeight: 86
                        radius: Theme.tileRadius
                        color: root.cardBg(root.frStatus)
                        border.width: 1
                        border.color: root.cardBorder(root.frStatus)

                        Column {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 2
                            Text { anchors.right: parent.right; font.family: Theme.fontSans; font.pixelSize: 12; font.weight: Font.DemiBold; color: Theme.secondaryReadout; text: "Trước phải (FR)" }
                            Text {
                                anchors.right: parent.right
                                font.family: Theme.fontMono; font.pixelSize: 22; font.bold: true
                                color: root.cardValueColor(root.frStatus)
                                text: TelemetryStore.formatPressure(TelemetryStore.tpmsFR, TelemetryStore.pressureUnit)
                            }
                            Text { anchors.right: parent.right; font.family: Theme.fontMono; font.pixelSize: 11; color: Theme.mutedLabel; text: TelemetryStore.pressureUnit }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    // RR Card
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 86
                        implicitHeight: 86
                        radius: Theme.tileRadius
                        color: root.cardBg(root.rrStatus)
                        border.width: 1
                        border.color: root.cardBorder(root.rrStatus)

                        Column {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 2
                            Text { anchors.right: parent.right; font.family: Theme.fontSans; font.pixelSize: 12; font.weight: Font.DemiBold; color: Theme.secondaryReadout; text: "Sau phải (RR)" }
                            Text {
                                anchors.right: parent.right
                                font.family: Theme.fontMono; font.pixelSize: 22; font.bold: true
                                color: root.cardValueColor(root.rrStatus)
                                text: TelemetryStore.formatPressure(TelemetryStore.tpmsRR, TelemetryStore.pressureUnit)
                            }
                            Text { anchors.right: parent.right; font.family: Theme.fontMono; font.pixelSize: 11; color: Theme.mutedLabel; text: TelemetryStore.pressureUnit }
                        }
                    }
                }
            }
        }

        // 3. BOTTOM: Gear Selector (P R N D) & Parking Brake (EPB)
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 58
            radius: Theme.panelRadius
            color: Theme.instrumentRecess
            border.width: 1
            border.color: Theme.hairlineBezel

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14

                Row {
                    spacing: 6
                    Repeater {
                        model: ["P", "R", "N", "D"]
                        delegate: Rectangle {
                            required property string modelData
                            readonly property bool isActive: TelemetryStore.gearPosition === modelData
                            width: 40; height: 36; radius: Theme.pillRadius
                            color: {
                                if (!isActive) return "transparent"
                                if (modelData === "D") return Theme.telemetryCyanDim
                                if (modelData === "R") return Theme.isoAmberBg
                                return "#1af8fafc"
                            }
                            border.width: 1
                            border.color: {
                                if (!isActive) return "transparent"
                                if (modelData === "D") return Theme.telemetryCyan
                                if (modelData === "R") return Theme.isoAmber
                                return "#59f8fafc"
                            }

                            Text {
                                anchors.centerIn: parent
                                font.family: Theme.fontMono
                                font.pixelSize: 17
                                font.weight: Font.DemiBold
                                color: {
                                    if (!isActive) return Theme.mutedLabel
                                    if (modelData === "D") return Theme.telemetryCyan
                                    if (modelData === "R") return Theme.isoAmber
                                    return Theme.primaryReadout
                                }
                                text: modelData
                            }
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                Rectangle {
                    implicitWidth: epbRow.implicitWidth + 24
                    implicitHeight: 34
                    radius: Theme.pillRadius
                    color: TelemetryStore.parkingBrake ? Theme.isoCrimsonBg : "transparent"
                    border.width: 1
                    border.color: TelemetryStore.parkingBrake ? Theme.isoCrimson : Theme.hairlineBezel

                    Row {
                        id: epbRow
                        anchors.centerIn: parent
                        spacing: 8

                        IsoIcon {
                            iconName: "parkingBrake"
                            size: 18
                            anchors.verticalCenter: parent.verticalCenter
                            color: TelemetryStore.parkingBrake ? Theme.isoCrimson : Theme.secondaryReadout
                        }

                        Text {
                            font.family: Theme.fontSans
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            color: TelemetryStore.parkingBrake ? Theme.isoCrimson : Theme.secondaryReadout
                            text: TelemetryStore.parkingBrake ? "Phanh đỗ: Kéo" : "Phanh đỗ: Nhả"
                        }
                    }
                }
            }
        }
    }
}
