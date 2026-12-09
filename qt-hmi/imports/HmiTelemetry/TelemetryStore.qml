pragma Singleton
import QtQuick

QtObject {
    id: store

    // Original diagram signals
    property bool turnLeft: false
    property bool turnRight: false
    property bool hazardLight: false
    property real speedSim: 0         // 0 - 240 km/h
    property real fuelSim: 72         // 0 - 100 %
    property bool doorAlert: false
    property bool doorFL: false
    property bool doorFR: false
    property bool doorRL: false
    property bool doorRR: false
    property bool seatBeltAlert: false
    property real rpmSim: 850         // 0 - 8000 RPM
    property real batteryVoltage: 13.8 // 10.0 - 15.5 V

    // Extended signals
    property string gearPosition: "P" // "P" | "R" | "N" | "D"
    property bool parkingBrake: true  // true = EPB engaged
    property real coolantTempSim: 88  // 50 - 130 °C
    property real tpmsFL: 33          // PSI
    property real tpmsFR: 33
    property real tpmsRL: 32
    property real tpmsRR: 32

    // UI state
    property string pressureUnit: "PSI" // "PSI" | "BAR"
    property bool autoDrive: false
    property string serialStatus: "disconnected"
    property string serialMessage: "Chế độ giả lập cục bộ"

    // CAN Link & MCU P1 ACK status
    property bool canConnected: false
    property bool canLinkAlive: false
    property int alertMask: 0
    property int ackMask: 0
    readonly property bool hasUnackedP1: (alertMask & ~ackMask) !== 0

    // Alert queue & acknowledgment
    property var acknowledgedIds: []
    property int activeAlertIndex: 0

    // Derived reactive properties
    readonly property bool anyDoorOpen: doorAlert || doorFL || doorFR || doorRL || doorRR
    readonly property bool showDoorFL: doorFL || (doorAlert && !doorFR && !doorRL && !doorRR)
    readonly property bool doorDanger: anyDoorOpen && (speedSim > 0 || gearPosition === "D" || gearPosition === "R")

    readonly property int filledFuelBlocks: fuelSim <= 0
                                            ? 0
                                            : Math.min(6, Math.max(1, Math.ceil((fuelSim / 100.0) * 6)))
    readonly property string fuelStatus: getFuelStatus(fuelSim)
    readonly property string coolantStatus: getCoolantStatus(coolantTempSim)
    readonly property string batteryStatus: getBatteryStatus(batteryVoltage)
    readonly property string worstTireStatus: getWorstTireStatus(tpmsFL, tpmsFR, tpmsRL, tpmsRR)

    readonly property var allAlerts: evaluateAlerts(
        speedSim, rpmSim, fuelSim, coolantTempSim, batteryVoltage,
        gearPosition, parkingBrake, hazardLight, seatBeltAlert,
        doorAlert, doorFL, doorFR, doorRL, doorRR,
        tpmsFL, tpmsFR, tpmsRL, tpmsRR
    )

    readonly property var visibleAlerts: filterVisibleAlerts(allAlerts, acknowledgedIds)
    readonly property int acknowledgedCount: Math.max(0, allAlerts.length - visibleAlerts.length)

    onAllAlertsChanged: {
        // Auto-clear acknowledged IDs when their fault resolves
        var activeSet = {}
        for (var i = 0; i < allAlerts.length; i++) {
            activeSet[allAlerts[i].id] = true
        }
        var kept = []
        for (var j = 0; j < acknowledgedIds.length; j++) {
            if (activeSet[acknowledgedIds[j]]) {
                kept.push(acknowledgedIds[j])
            }
        }
        if (kept.length !== acknowledgedIds.length) {
            acknowledgedIds = kept
        }
        if (activeAlertIndex >= visibleAlerts.length) {
            activeAlertIndex = 0
        }
    }

    function getTireStatus(psi) {
        if (psi < 26 || psi > 40) return "critical"
        if (psi < 30 || psi > 36) return "warning"
        return "normal"
    }

    function getWorstTireStatus(fl, fr, rl, rr) {
        var list = [getTireStatus(fl), getTireStatus(fr), getTireStatus(rl), getTireStatus(rr)]
        if (list.indexOf("critical") !== -1) return "critical"
        if (list.indexOf("warning") !== -1) return "warning"
        return "normal"
    }

    function getFuelStatus(pct) {
        if (pct <= 7) return "critical"
        if (pct <= 15) return "warning"
        return "normal"
    }

    function getCoolantStatus(tempC) {
        if (tempC >= 115) return "critical"
        if (tempC >= 105) return "warning"
        return "normal"
    }

    function getBatteryStatus(volts) {
        if (volts < 11.5 || volts > 15.2) return "critical"
        if (volts < 12.0 || volts > 14.8) return "warning"
        return "normal"
    }

    function formatPressure(psi, unit) {
        if (unit === "BAR") {
            return (psi * 0.0689476).toFixed(2)
        }
        return Math.round(psi).toString()
    }

    function openDoorListText() {
        var list = []
        if (showDoorFL) list.push("FL")
        if (doorFR) list.push("FR")
        if (doorRL) list.push("RL")
        if (doorRR) list.push("RR")
        return list.join(", ")
    }

    function evaluateAlerts(
        speed, rpm, fuel, coolant, batt,
        gear, epb, hazard, seatbelt,
        dAlert, dFL, dFR, dRL, dRR,
        tFL, tFR, tRL, tRR
    ) {
        var alerts = []
        var moving = speed > 0
        var inDriveGear = gear === "D" || gear === "R"
        var hasDoor = dAlert || dFL || dFR || dRL || dRR

        // 1. Engine Overheat
        if (coolant >= 115) {
            alerts.push({
                id: "engine_overheat_crit",
                severity: "critical",
                priority: 10,
                title: "Quá nhiệt động cơ",
                detail: "Nhiệt độ nước làm mát " + Math.round(coolant) + "°C. Dừng xe an toàn và tắt máy.",
                dismissible: false
            })
        } else if (coolant >= 105) {
            alerts.push({
                id: "engine_temp_warn",
                severity: "warning",
                priority: 50,
                title: "Nhiệt độ động cơ cao",
                detail: "Nước làm mát đang ở " + Math.round(coolant) + "°C. Giảm tải và kiểm tra hệ thống làm mát.",
                dismissible: true
            })
        }

        // 2. Parking Brake Conflict
        if (epb && moving) {
            alerts.push({
                id: "epb_driving_crit",
                severity: "critical",
                priority: 15,
                title: "Phanh đỗ đang kéo khi di chuyển",
                detail: "Xe đang chạy ở " + Math.round(speed) + " km/h với phanh tay kích hoạt. Nhả phanh đỗ ngay.",
                dismissible: false
            })
        } else if (epb && inDriveGear && !moving) {
            alerts.push({
                id: "epb_in_gear_warn",
                severity: "warning",
                priority: 55,
                title: "Phanh đỗ đang kích hoạt",
                detail: "Đang ở số " + gear + ". Nhả phanh đỗ trước khi tăng ga.",
                dismissible: true
            })
        }

        // 3. Door Alert
        if (hasDoor) {
            var labels = []
            if (dFL || (dAlert && !dFR && !dRL && !dRR)) labels.push("FL")
            if (dFR) labels.push("FR")
            if (dRL) labels.push("RL")
            if (dRR) labels.push("RR")
            var suffix = labels.length > 0 ? " (" + labels.join(", ") + ")" : ""

            if (moving || inDriveGear) {
                alerts.push({
                    id: "door_open_driving_crit",
                    severity: "critical",
                    priority: 20,
                    title: "Cửa xe đang mở" + suffix,
                    detail: "Đóng kín tất cả các cửa trước khi tiếp tục di chuyển.",
                    dismissible: false
                })
            } else {
                alerts.push({
                    id: "door_open_parked_warn",
                    severity: "warning",
                    priority: 65,
                    title: "Cửa xe chưa đóng" + suffix,
                    detail: "Kiểm tra và đóng chặt cửa trước khi khởi hành.",
                    dismissible: true
                })
            }
        }

        // 4. Tire Pressure (TPMS)
        var tires = [
            { key: "FL", val: tFL },
            { key: "FR", val: tFR },
            { key: "RL", val: tRL },
            { key: "RR", val: tRR }
        ]
        var critTires = []
        var warnTires = []
        for (var i = 0; i < tires.length; i++) {
            var st = getTireStatus(tires[i].val)
            if (st === "critical") critTires.push(tires[i].key + " " + Math.round(tires[i].val) + " PSI")
            else if (st === "warning") warnTires.push(tires[i].key + " " + Math.round(tires[i].val) + " PSI")
        }

        if (critTires.length > 0) {
            alerts.push({
                id: "tpms_crit",
                severity: "critical",
                priority: 25,
                title: "Áp suất lốp nguy hiểm",
                detail: critTires.join(", ") + ". Giảm tốc độ và kiểm tra lốp ngay.",
                dismissible: false
            })
        } else if (warnTires.length > 0) {
            alerts.push({
                id: "tpms_warn",
                severity: "warning",
                priority: 60,
                title: "Áp suất lốp lệch chuẩn",
                detail: warnTires.join(", ") + ". Chuẩn khuyến nghị 30–36 PSI.",
                dismissible: true
            })
        }

        // 5. Fuel Level
        if (fuel <= 7) {
            alerts.push({
                id: "fuel_crit",
                severity: "critical",
                priority: 30,
                title: "Nhiên liệu cạn kiệt",
                detail: "Mức nhiên liệu chỉ còn " + Math.round(fuel) + "%. Tiếp nhiên liệu ngay lập tức.",
                dismissible: false
            })
        } else if (fuel <= 15) {
            alerts.push({
                id: "fuel_low_warn",
                severity: "warning",
                priority: 52,
                title: "Nhiên liệu thấp",
                detail: "Còn " + Math.round(fuel) + "% nhiên liệu. Cần sớm nạp thêm nhiên liệu.",
                dismissible: true
            })
        }

        // 6. Seat Belt
        if (seatbelt) {
            if (speed >= 15) {
                alerts.push({
                    id: "seatbelt_crit",
                    severity: "critical",
                    priority: 32,
                    title: "Chưa thắt dây an toàn",
                    detail: "Thắt dây an toàn ngay khi xe đang di chuyển.",
                    dismissible: false
                })
            } else {
                alerts.push({
                    id: "seatbelt_warn",
                    severity: "warning",
                    priority: 70,
                    title: "Nhắc thắt dây an toàn",
                    detail: "Vui lòng cài dây an toàn trước khi khởi hành.",
                    dismissible: true
                })
            }
        }

        // 7. Battery Voltage
        if (batt < 11.5 || batt > 15.2) {
            alerts.push({
                id: "battery_crit",
                severity: "critical",
                priority: 35,
                title: "Cảnh báo hệ thống điện ắc quy",
                detail: "Điện áp " + batt.toFixed(1) + "V vượt ngưỡng an toàn (11.5–15.2V).",
                dismissible: false
            })
        } else if (batt < 12.0 || batt > 14.8) {
            alerts.push({
                id: "battery_warn",
                severity: "warning",
                priority: 75,
                title: "Điện áp ắc quy bất thường",
                detail: "Điện áp hiện tại " + batt.toFixed(1) + "V. Kiểm tra máy phát và ắc quy.",
                dismissible: true
            })
        }

        // 8. Hazard Info
        if (hazard) {
            alerts.push({
                id: "hazard_info",
                severity: "info",
                priority: 90,
                title: "Đèn cảnh báo nguy hiểm đang bật",
                detail: "Cả hai đèn xi-nhan đang nhấp nháy đồng bộ.",
                dismissible: true
            })
        }

        alerts.sort(function(a, b) { return a.priority - b.priority })
        return alerts
    }

    function filterVisibleAlerts(list, ackList) {
        var result = []
        for (var i = 0; i < list.length; i++) {
            var item = list[i]
            if (!item.dismissible || ackList.indexOf(item.id) === -1) {
                result.push(item)
            }
        }
        return result
    }

    function acknowledgeAlert(id) {
        if (acknowledgedIds.indexOf(id) === -1) {
            acknowledgedIds = acknowledgedIds.concat([id])
        }
    }

    function restoreAcknowledged() {
        acknowledgedIds = []
    }

    function cycleAlert() {
        if (visibleAlerts.length > 1) {
            activeAlertIndex = (activeAlertIndex + 1) % visibleAlerts.length
        }
    }

    function selectGear(gear) {
        autoDrive = false
        gearPosition = gear
        if (gear === "P" || gear === "N") {
            speedSim = 0
            rpmSim = 850
        }
    }

    function applyPatch(data) {
        if (!data) return
        if (typeof data.turn_left === "boolean") turnLeft = data.turn_left
        if (typeof data.turn_right === "boolean") turnRight = data.turn_right
        if (typeof data.hazard_light === "boolean") hazardLight = data.hazard_light
        if (typeof data.hazzard_light === "boolean") hazardLight = data.hazzard_light
        if (typeof data.speed_sim === "number") speedSim = Math.max(0, Math.min(240, data.speed_sim))
        if (typeof data.rpm_sim === "number") rpmSim = Math.max(0, Math.min(8000, data.rpm_sim))
        if (typeof data.fuel_sim === "number") fuelSim = Math.max(0, Math.min(100, data.fuel_sim))
        if (typeof data.coolant_temp_sim === "number") coolantTempSim = Math.max(50, Math.min(130, data.coolant_temp_sim))
        if (typeof data.batteries === "number") batteryVoltage = Math.max(10, Math.min(15.5, data.batteries))
        if (typeof data.seat_belt_alert === "boolean") seatBeltAlert = data.seat_belt_alert
        if (typeof data.parking_brake === "boolean") parkingBrake = data.parking_brake

        var hasPerDoor = (typeof data.door_fl === "boolean") ||
                         (typeof data.door_fr === "boolean") ||
                         (typeof data.door_rl === "boolean") ||
                         (typeof data.door_rr === "boolean")
        if (typeof data.door_fl === "boolean") doorFL = data.door_fl
        if (typeof data.door_fr === "boolean") doorFR = data.door_fr
        if (typeof data.door_rl === "boolean") doorRL = data.door_rl
        if (typeof data.door_rr === "boolean") doorRR = data.door_rr
        if (typeof data.door_alert === "boolean") {
            doorAlert = data.door_alert
            if (!data.door_alert && !hasPerDoor) {
                doorFL = false; doorFR = false; doorRL = false; doorRR = false
            }
        } else if (hasPerDoor) {
            doorAlert = doorFL || doorFR || doorRL || doorRR
        }

        if (data.gear_position === "P" || data.gear_position === "R" || data.gear_position === "N" || data.gear_position === "D") {
            gearPosition = data.gear_position
        }
        if (typeof data.tpms_fl === "number") tpmsFL = Math.max(0, Math.min(50, data.tpms_fl))
        if (typeof data.tpms_fr === "number") tpmsFR = Math.max(0, Math.min(50, data.tpms_fr))
        if (typeof data.tpms_rl === "number") tpmsRL = Math.max(0, Math.min(50, data.tpms_rl))
        if (typeof data.tpms_rr === "number") tpmsRR = Math.max(0, Math.min(50, data.tpms_rr))
        if (data.tpms) {
            if (typeof data.tpms.fl === "number") tpmsFL = Math.max(0, Math.min(50, data.tpms.fl))
            if (typeof data.tpms.fr === "number") tpmsFR = Math.max(0, Math.min(50, data.tpms.fr))
            if (typeof data.tpms.rl === "number") tpmsRL = Math.max(0, Math.min(50, data.tpms.rl))
            if (typeof data.tpms.rr === "number") tpmsRR = Math.max(0, Math.min(50, data.tpms.rr))
        }
        if (typeof data.alert_mask === "number") alertMask = data.alert_mask
        if (typeof data.ack_mask === "number") ackMask = data.ack_mask
    }

    function applyJsonLine(rawLine) {
        try {
            applyPatch(JSON.parse(rawLine))
        } catch (e) {
            // Ignore malformed UART frames
        }
    }
}
