import QtQuick
import QtQuick.Layouts
import HmiTheme
import HmiTelemetry

Rectangle {
    id: root

    property bool blinkOn: true

    implicitHeight: 78
    color: Theme.instrumentRecess

    // Bottom hairline divider
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.hairlineBezel
    }

    readonly property bool leftLit: (TelemetryStore.turnLeft || TelemetryStore.hazardLight) && blinkOn
    readonly property bool rightLit: (TelemetryStore.turnRight || TelemetryStore.hazardLight) && blinkOn

    readonly property string doorState: TelemetryStore.doorDanger
                                        ? "critical"
                                        : (TelemetryStore.anyDoorOpen ? "amber" : "")
    readonly property string seatbeltState: (TelemetryStore.seatBeltAlert && TelemetryStore.speedSim >= 15)
                                            ? "critical"
                                            : (TelemetryStore.seatBeltAlert ? "amber" : "")
    readonly property string fuelState: TelemetryStore.fuelStatus === "critical"
                                        ? "critical"
                                        : (TelemetryStore.fuelStatus === "warning" ? "amber" : "")
    readonly property string coolantState: TelemetryStore.coolantStatus === "critical"
                                           ? "critical"
                                           : (TelemetryStore.coolantStatus === "warning" ? "amber" : "")
    readonly property string battState: TelemetryStore.batteryStatus === "critical"
                                        ? "critical"
                                        : (TelemetryStore.batteryStatus === "warning" ? "amber" : "")
    readonly property string tpmsState: TelemetryStore.worstTireStatus === "critical"
                                        ? "critical"
                                        : (TelemetryStore.worstTireStatus === "warning" ? "amber" : "")
    readonly property string epbState: TelemetryStore.parkingBrake ? "critical" : ""

    function iconColor(state) {
        if (state === "critical") return Theme.isoCrimson
        if (state === "amber") return Theme.isoAmber
        return Theme.telltaleDim
    }

    function pillBg(state) {
        if (state === "critical") return Theme.isoCrimsonBg
        if (state === "amber") return Theme.isoAmberBg
        return "transparent"
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        spacing: 12

        // Left Turn Signal (42px)
        Item {
            Layout.preferredWidth: 92
            Layout.preferredHeight: 50

            IsoIcon {
                anchors.centerIn: parent
                iconName: "turnLeft"
                size: 42
                color: root.leftLit ? Theme.isoEmerald : Theme.turnDim
            }
        }

        // Central 8 ISO Telltales (centered horizontally, 30-33px inside 54x48 pills)
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Row {
                anchors.centerIn: parent
                spacing: 20

                // Seatbelt
                Rectangle {
                    width: 54; height: 48; radius: 8
                    color: root.pillBg(root.seatbeltState)
                    IsoIcon {
                        anchors.centerIn: parent
                        iconName: "seatbelt"; size: 33
                        color: root.iconColor(root.seatbeltState)
                    }
                }

                // Door Open
                Rectangle {
                    width: 54; height: 48; radius: 8
                    color: root.pillBg(root.doorState)
                    IsoIcon {
                        anchors.centerIn: parent
                        iconName: "door"; size: 33
                        color: root.iconColor(root.doorState)
                    }
                }

                // Low Fuel
                Rectangle {
                    width: 54; height: 48; radius: 8
                    color: root.pillBg(root.fuelState)
                    IsoIcon {
                        anchors.centerIn: parent
                        iconName: "fuel"; size: 30
                        color: root.iconColor(root.fuelState)
                    }
                }

                // Coolant Overheat
                Rectangle {
                    width: 54; height: 48; radius: 8
                    color: root.pillBg(root.coolantState)
                    IsoIcon {
                        anchors.centerIn: parent
                        iconName: "coolant"; size: 32
                        color: root.iconColor(root.coolantState)
                    }
                }

                // Battery
                Rectangle {
                    width: 54; height: 48; radius: 8
                    color: root.pillBg(root.battState)
                    IsoIcon {
                        anchors.centerIn: parent
                        iconName: "battery"; size: 32
                        color: root.iconColor(root.battState)
                    }
                }

                // TPMS
                Rectangle {
                    width: 54; height: 48; radius: 8
                    color: root.pillBg(root.tpmsState)
                    IsoIcon {
                        anchors.centerIn: parent
                        iconName: "tpms"; size: 33
                        color: root.iconColor(root.tpmsState)
                    }
                }

                // Parking Brake (EPB)
                Rectangle {
                    width: 54; height: 48; radius: 8
                    color: root.pillBg(root.epbState)
                    IsoIcon {
                        anchors.centerIn: parent
                        iconName: "parkingBrake"; size: 33
                        color: root.iconColor(root.epbState)
                    }
                }

                // Hazard
                Rectangle {
                    width: 54; height: 48; radius: 8
                    color: TelemetryStore.hazardLight ? Theme.isoCrimsonBg : "transparent"
                    opacity: TelemetryStore.hazardLight ? (root.blinkOn ? 1.0 : 0.35) : 1.0
                    IsoIcon {
                        anchors.centerIn: parent
                        iconName: "hazard"; size: 33
                        color: TelemetryStore.hazardLight ? Theme.isoCrimson : Theme.telltaleDim
                    }
                }
            }
        }

        // Right Turn Signal (42px)
        Item {
            Layout.preferredWidth: 92
            Layout.preferredHeight: 50

            IsoIcon {
                anchors.centerIn: parent
                iconName: "turnRight"
                size: 42
                color: root.rightLit ? Theme.isoEmerald : Theme.turnDim
            }
        }
    }
}
