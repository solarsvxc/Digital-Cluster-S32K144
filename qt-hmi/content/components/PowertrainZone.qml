import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
import HmiTheme
import HmiTelemetry

Item {
    id: root

    implicitWidth: 520
    implicitHeight: 642
    clip: true

    readonly property real maxRpm: 8000
    readonly property real rpmClamped: Math.min(maxRpm, Math.max(0, TelemetryStore.rpmSim))
    readonly property bool isRedline: rpmClamped >= 6500
    readonly property real startAngle: 135
    readonly property real sweepAngle: 270
    readonly property real redlineStartAngle: startAngle + (6500.0 / maxRpm) * sweepAngle
    readonly property real redlineSweepAngle: (1500.0 / maxRpm) * sweepAngle
    readonly property real activeSweepAngle: rpmClamped > 20
                                             ? Math.max(1.0, Math.round(((rpmClamped / maxRpm) * sweepAngle) * 2.0) / 2.0)
                                             : 0

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        // Zone Heading
        RowLayout {
            Layout.fillWidth: true
            Text {
                font.family: Theme.fontSans
                font.pixelSize: 14
                font.weight: Font.Medium
                color: Theme.secondaryReadout
                text: "Vòng tua động cơ"
            }
            Item { Layout.fillWidth: true }
            Text {
                font.family: Theme.fontMono
                font.pixelSize: 12
                color: Theme.mutedLabel
                text: "×1000 RPM"
            }
        }

        // Enlarged 380x325 Radial RPM Gauge
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 310

            Item {
                id: rpmCanvas
                width: 380
                height: 325
                anchors.centerIn: parent

                Item {
                    width: 240
                    height: 205
                    transformOrigin: Item.TopLeft
                    scale: rpmCanvas.width / 240.0

                    Shape {
                        anchors.fill: parent

                        // Base Track
                        ShapePath {
                            fillColor: "transparent"
                            strokeColor: Theme.gaugeTrack
                            strokeWidth: 12
                            capStyle: ShapePath.FlatCap
                            PathAngleArc {
                                centerX: 120; centerY: 115
                                radiusX: 88; radiusY: 88
                                startAngle: root.startAngle
                                sweepAngle: root.sweepAngle
                            }
                        }

                        // Redline Zone
                        ShapePath {
                            fillColor: "transparent"
                            strokeColor: "#59ef4444"
                            strokeWidth: 12
                            capStyle: ShapePath.FlatCap
                            PathAngleArc {
                                centerX: 120; centerY: 115
                                radiusX: 88; radiusY: 88
                                startAngle: root.redlineStartAngle
                                sweepAngle: root.redlineSweepAngle
                            }
                        }

                        // Active RPM Sweep
                        ShapePath {
                            fillColor: "transparent"
                            strokeColor: root.activeSweepAngle > 0
                                         ? (root.isRedline ? Theme.isoCrimson : Theme.telemetryCyan)
                                         : "transparent"
                            strokeWidth: 12
                            capStyle: ShapePath.FlatCap
                            PathAngleArc {
                                centerX: 120; centerY: 115
                                radiusX: 88; radiusY: 88
                                startAngle: root.startAngle
                                sweepAngle: root.activeSweepAngle
                            }
                        }
                    }

                    // Major Ticks 0..8
                    Repeater {
                        model: 9
                        delegate: Item {
                            required property int index
                            anchors.fill: parent
                            readonly property real angleDeg: root.startAngle + (index / 8.0) * root.sweepAngle
                            readonly property real angleRad: angleDeg * Math.PI / 180.0
                            readonly property bool inRedline: index >= 7

                            Shape {
                                anchors.fill: parent
                                ShapePath {
                                    fillColor: "transparent"
                                    strokeColor: inRedline ? Theme.isoCrimson : "#475569"
                                    strokeWidth: 2
                                    startX: 120 + 74 * Math.cos(angleRad)
                                    startY: 115 + 74 * Math.sin(angleRad)
                                    PathLine {
                                        x: 120 + 82 * Math.cos(angleRad)
                                        y: 115 + 82 * Math.sin(angleRad)
                                    }
                                }
                            }

                            Text {
                                x: 120 + 62 * Math.cos(angleRad) - width / 2
                                y: 115 + 62 * Math.sin(angleRad) - height / 2
                                font.family: Theme.fontMono
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: inRedline ? "#f87171" : Theme.secondaryReadout
                                text: index.toString()
                            }
                        }
                    }

                    // Digital RPM Center Readout
                    Column {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 96
                        spacing: 2

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            font.family: Theme.fontMono
                            font.pixelSize: 30
                            font.bold: true
                            color: root.isRedline ? Theme.isoCrimsonLight : Theme.primaryReadout
                            text: Math.round(root.rpmClamped).toString()
                        }

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            font.family: Theme.fontSans
                            font.pixelSize: 11
                            font.weight: Font.Medium
                            color: Theme.mutedLabel
                            text: "RPM"
                        }
                    }
                }
            }
        }

        // Divider
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.hairlineSubtle
        }

        // 6-Block Fuel Gauge (No 6/6 percentage text)
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8

            Row {
                spacing: 7
                IsoIcon {
                    iconName: "fuel"
                    size: 16
                    anchors.verticalCenter: parent.verticalCenter
                    color: TelemetryStore.fuelStatus === "critical"
                           ? Theme.isoCrimson
                           : (TelemetryStore.fuelStatus === "warning" ? Theme.isoAmber : Theme.secondaryReadout)
                }
                Text {
                    font.family: Theme.fontSans
                    font.pixelSize: 14
                    font.weight: Font.Medium
                    color: TelemetryStore.fuelStatus === "critical"
                           ? Theme.isoCrimson
                           : (TelemetryStore.fuelStatus === "warning" ? Theme.isoAmber : Theme.secondaryReadout)
                    text: "Nhiên liệu"
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Repeater {
                    model: 6
                    delegate: Rectangle {
                        required property int index
                        readonly property bool isLit: index < TelemetryStore.filledFuelBlocks
                        Layout.fillWidth: true
                        height: 16
                        radius: 3
                        color: {
                            if (!isLit) return Theme.instrumentRecess
                            if (TelemetryStore.fuelStatus === "critical") return Theme.isoCrimson
                            if (TelemetryStore.fuelStatus === "warning") return Theme.isoAmber
                            return Theme.telemetryCyan
                        }
                        border.width: 1
                        border.color: {
                            if (!isLit) return Theme.hairlineBezel
                            if (TelemetryStore.fuelStatus === "critical") return Theme.isoCrimsonLight
                            if (TelemetryStore.fuelStatus === "warning") return Theme.isoAmberLight
                            return Theme.telemetryCyanLight
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Text {
                    font.family: Theme.fontMono
                    font.pixelSize: 12
                    color: TelemetryStore.fuelStatus !== "normal" ? Theme.isoAmber : Theme.mutedLabel
                    text: "E"
                }
                Item { Layout.fillWidth: true }
                Text {
                    font.family: Theme.fontMono
                    font.pixelSize: 12
                    color: Theme.mutedLabel
                    text: "F"
                }
            }
        }

        // Numeric-Only Color-Coded Tiles: Coolant Temp & Battery
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            // Coolant Temp Tile
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 78
                radius: Theme.tileRadius
                color: TelemetryStore.coolantStatus === "critical"
                       ? Theme.isoCrimsonTileBg
                       : (TelemetryStore.coolantStatus === "warning" ? Theme.isoAmberTileBg : Theme.instrumentRecess)
                border.width: 1
                border.color: TelemetryStore.coolantStatus === "critical"
                              ? Theme.isoCrimson
                              : (TelemetryStore.coolantStatus === "warning" ? Theme.isoAmber : Theme.hairlineBezel)

                Column {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 6

                    Row {
                        spacing: 6
                        IsoIcon {
                            iconName: "coolant"
                            size: 17
                            anchors.verticalCenter: parent.verticalCenter
                            color: TelemetryStore.coolantStatus === "critical"
                                   ? Theme.isoCrimsonLight
                                   : (TelemetryStore.coolantStatus === "warning" ? Theme.isoAmberLight : Theme.secondaryReadout)
                        }
                        Text {
                            font.family: Theme.fontSans
                            font.pixelSize: 13
                            font.weight: Font.Medium
                            color: TelemetryStore.coolantStatus === "critical"
                                   ? Theme.isoCrimsonLight
                                   : (TelemetryStore.coolantStatus === "warning" ? Theme.isoAmberLight : Theme.secondaryReadout)
                            text: "Nhiệt độ động cơ"
                        }
                    }

                    RowLayout {
                        spacing: 4
                        Text {
                            Layout.alignment: Qt.AlignBaseline
                            font.family: Theme.fontMono
                            font.pixelSize: 28
                            font.bold: true
                            color: TelemetryStore.coolantStatus === "critical"
                                   ? Theme.isoCrimson
                                   : (TelemetryStore.coolantStatus === "warning" ? Theme.isoAmber : Theme.primaryReadout)
                            text: Math.round(TelemetryStore.coolantTempSim).toString()
                        }
                        Text {
                            Layout.alignment: Qt.AlignBaseline
                            font.family: Theme.fontMono
                            font.pixelSize: 15
                            font.weight: Font.Medium
                            color: TelemetryStore.coolantStatus === "critical"
                                   ? Theme.isoCrimson
                                   : (TelemetryStore.coolantStatus === "warning" ? Theme.isoAmber : Theme.secondaryReadout)
                            text: "°C"
                        }
                    }
                }
            }

            // Battery Tile
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 78
                radius: Theme.tileRadius
                color: TelemetryStore.batteryStatus === "critical"
                       ? Theme.isoCrimsonTileBg
                       : (TelemetryStore.batteryStatus === "warning" ? Theme.isoAmberTileBg : Theme.instrumentRecess)
                border.width: 1
                border.color: TelemetryStore.batteryStatus === "critical"
                              ? Theme.isoCrimson
                              : (TelemetryStore.batteryStatus === "warning" ? Theme.isoAmber : Theme.hairlineBezel)

                Column {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 6

                    Row {
                        spacing: 6
                        IsoIcon {
                            iconName: "battery"
                            size: 17
                            anchors.verticalCenter: parent.verticalCenter
                            color: TelemetryStore.batteryStatus === "critical"
                                   ? Theme.isoCrimsonLight
                                   : (TelemetryStore.batteryStatus === "warning" ? Theme.isoAmberLight : Theme.secondaryReadout)
                        }
                        Text {
                            font.family: Theme.fontSans
                            font.pixelSize: 13
                            font.weight: Font.Medium
                            color: TelemetryStore.batteryStatus === "critical"
                                   ? Theme.isoCrimsonLight
                                   : (TelemetryStore.batteryStatus === "warning" ? Theme.isoAmberLight : Theme.secondaryReadout)
                            text: "Ắc quy"
                        }
                    }

                    RowLayout {
                        spacing: 4
                        Text {
                            Layout.alignment: Qt.AlignBaseline
                            font.family: Theme.fontMono
                            font.pixelSize: 28
                            font.bold: true
                            color: TelemetryStore.batteryStatus === "critical"
                                   ? Theme.isoCrimson
                                   : (TelemetryStore.batteryStatus === "warning" ? Theme.isoAmber : Theme.primaryReadout)
                            text: TelemetryStore.batteryVoltage.toFixed(1)
                        }
                        Text {
                            Layout.alignment: Qt.AlignBaseline
                            font.family: Theme.fontMono
                            font.pixelSize: 15
                            font.weight: Font.Medium
                            color: TelemetryStore.batteryStatus === "critical"
                                   ? Theme.isoCrimson
                                   : (TelemetryStore.batteryStatus === "warning" ? Theme.isoAmber : Theme.secondaryReadout)
                            text: "V"
                        }
                    }
                }
            }
        }
    }
}
