import type {
  AlertItem,
  DoorState,
  MetricStatus,
  PressureUnit,
  TireKey,
  VehicleTelemetry,
} from '../types/telemetry';

export const TIRE_SHORT: Record<TireKey, string> = {
  fl: 'FL',
  fr: 'FR',
  rl: 'RL',
  rr: 'RR',
};

export function getTireStatus(psi: number): MetricStatus {
  if (psi < 26 || psi > 40) return 'critical';
  if (psi < 30 || psi > 36) return 'warning';
  return 'normal';
}

export function getWorstTireStatus(tpms: VehicleTelemetry['tpms']): MetricStatus {
  const statuses = (['fl', 'fr', 'rl', 'rr'] as TireKey[]).map((k) =>
    getTireStatus(tpms[k]),
  );
  if (statuses.includes('critical')) return 'critical';
  if (statuses.includes('warning')) return 'warning';
  return 'normal';
}

export function getFuelStatus(fuelPct: number): MetricStatus {
  if (fuelPct <= 7) return 'critical';
  if (fuelPct <= 15) return 'warning';
  return 'normal';
}

export function getCoolantStatus(tempC: number): MetricStatus {
  if (tempC >= 115) return 'critical';
  if (tempC >= 105) return 'warning';
  return 'normal';
}

export function getBatteryStatus(volts: number): MetricStatus {
  if (volts < 11.5 || volts > 15.2) return 'critical';
  if (volts < 12.0 || volts > 14.8) return 'warning';
  return 'normal';
}

export function hasAnyDoorOpen(doors: DoorState, masterDoorAlert: boolean): boolean {
  return masterDoorAlert || doors.fl || doors.fr || doors.rl || doors.rr;
}

export function formatPressure(psi: number, unit: PressureUnit): string {
  if (unit === 'BAR') {
    return (psi * 0.0689476).toFixed(2);
  }
  return Math.round(psi).toString();
}

export function evaluateAlerts(t: VehicleTelemetry): AlertItem[] {
  const alerts: AlertItem[] = [];
  const moving = t.speed_sim > 0;
  const inDriveGear = t.gear_position === 'D' || t.gear_position === 'R';
  const doorOpen = hasAnyDoorOpen(t.doors, t.door_alert);

  // 1. Engine Overheat
  if (t.coolant_temp_sim >= 115) {
    alerts.push({
      id: 'engine_overheat_crit',
      severity: 'critical',
      priority: 10,
      title: 'Quá nhiệt động cơ',
      detail: `Nhiệt độ nước làm mát ${Math.round(t.coolant_temp_sim)}°C. Dừng xe an toàn và tắt máy.`,
      dismissible: false,
    });
  } else if (t.coolant_temp_sim >= 105) {
    alerts.push({
      id: 'engine_temp_warn',
      severity: 'warning',
      priority: 50,
      title: 'Nhiệt độ động cơ cao',
      detail: `Nước làm mát đang ở ${Math.round(t.coolant_temp_sim)}°C. Giảm tải và kiểm tra hệ thống làm mát.`,
      dismissible: true,
    });
  }

  // 2. Parking Brake Conflict
  if (t.parking_brake && moving) {
    alerts.push({
      id: 'epb_driving_crit',
      severity: 'critical',
      priority: 15,
      title: 'Phanh đỗ đang kéo khi di chuyển',
      detail: `Xe đang chạy ở ${Math.round(t.speed_sim)} km/h với phanh tay kích hoạt. Nhả phanh đỗ ngay.`,
      dismissible: false,
    });
  } else if (t.parking_brake && inDriveGear && !moving) {
    alerts.push({
      id: 'epb_in_gear_warn',
      severity: 'warning',
      priority: 55,
      title: 'Phanh đỗ đang kích hoạt',
      detail: `Đang ở số ${t.gear_position}. Nhả phanh đỗ trước khi tăng ga.`,
      dismissible: true,
    });
  }

  // 3. Door Alert
  if (doorOpen) {
    const showDoorFl =
      t.doors.fl || (t.door_alert && !t.doors.fr && !t.doors.rl && !t.doors.rr);
    const openLabels = (['fl', 'fr', 'rl', 'rr'] as TireKey[])
      .filter((k) => (k === 'fl' ? showDoorFl : t.doors[k]))
      .map((k) => TIRE_SHORT[k]);
    const doorSuffix = openLabels.length > 0 ? ` (${openLabels.join(', ')})` : '';

    if (moving || inDriveGear) {
      alerts.push({
        id: 'door_open_driving_crit',
        severity: 'critical',
        priority: 20,
        title: `Cửa xe đang mở${doorSuffix}`,
        detail: 'Đóng kín tất cả các cửa trước khi tiếp tục di chuyển.',
        dismissible: false,
      });
    } else {
      alerts.push({
        id: 'door_open_parked_warn',
        severity: 'warning',
        priority: 65,
        title: `Cửa xe chưa đóng${doorSuffix}`,
        detail: 'Kiểm tra và đóng chặt cửa trước khi khởi hành.',
        dismissible: true,
      });
    }
  }

  // 4. Tire Pressure (TPMS)
  const critTires = (['fl', 'fr', 'rl', 'rr'] as TireKey[]).filter(
    (k) => getTireStatus(t.tpms[k]) === 'critical',
  );
  const warnTires = (['fl', 'fr', 'rl', 'rr'] as TireKey[]).filter(
    (k) => getTireStatus(t.tpms[k]) === 'warning',
  );

  if (critTires.length > 0) {
    const summary = critTires
      .map((k) => `${TIRE_SHORT[k]} ${Math.round(t.tpms[k])} PSI`)
      .join(', ');
    alerts.push({
      id: 'tpms_crit',
      severity: 'critical',
      priority: 25,
      title: 'Áp suất lốp nguy hiểm',
      detail: `${summary}. Giảm tốc độ và kiểm tra lốp ngay.`,
      dismissible: false,
    });
  } else if (warnTires.length > 0) {
    const summary = warnTires
      .map((k) => `${TIRE_SHORT[k]} ${Math.round(t.tpms[k])} PSI`)
      .join(', ');
    alerts.push({
      id: 'tpms_warn',
      severity: 'warning',
      priority: 60,
      title: 'Áp suất lốp lệch chuẩn',
      detail: `${summary}. Chuẩn khuyến nghị 30–36 PSI.`,
      dismissible: true,
    });
  }

  // 5. Fuel Level
  if (t.fuel_sim <= 7) {
    alerts.push({
      id: 'fuel_crit',
      severity: 'critical',
      priority: 30,
      title: 'Nhiên liệu cạn kiệt',
      detail: `Mức nhiên liệu chỉ còn ${Math.round(t.fuel_sim)}%. Tiếp nhiên liệu ngay lập tức.`,
      dismissible: false,
    });
  } else if (t.fuel_sim <= 15) {
    alerts.push({
      id: 'fuel_low_warn',
      severity: 'warning',
      priority: 52,
      title: 'Nhiên liệu thấp',
      detail: `Còn ${Math.round(t.fuel_sim)}% nhiên liệu. Cần sớm nạp thêm nhiên liệu.`,
      dismissible: true,
    });
  }

  // 6. Seat Belt
  if (t.seat_belt_alert) {
    if (t.speed_sim >= 15) {
      alerts.push({
        id: 'seatbelt_crit',
        severity: 'critical',
        priority: 32,
        title: 'Chưa thắt dây an toàn',
        detail: 'Thắt dây an toàn ngay khi xe đang di chuyển.',
        dismissible: false,
      });
    } else {
      alerts.push({
        id: 'seatbelt_warn',
        severity: 'warning',
        priority: 70,
        title: 'Nhắc thắt dây an toàn',
        detail: 'Vui lòng cài dây an toàn trước khi khởi hành.',
        dismissible: true,
      });
    }
  }

  // 7. Battery Voltage
  if (t.batteries < 11.5 || t.batteries > 15.2) {
    alerts.push({
      id: 'battery_crit',
      severity: 'critical',
      priority: 35,
      title: 'Cảnh báo hệ thống điện ắc quy',
      detail: `Điện áp ${t.batteries.toFixed(1)}V vượt ngưỡng an toàn (11.5–15.2V).`,
      dismissible: false,
    });
  } else if (t.batteries < 12.0 || t.batteries > 14.8) {
    alerts.push({
      id: 'battery_warn',
      severity: 'warning',
      priority: 75,
      title: 'Điện áp ắc quy bất thường',
      detail: `Điện áp hiện tại ${t.batteries.toFixed(1)}V. Kiểm tra máy phát và ắc quy.`,
      dismissible: true,
    });
  }

  // 8. Hazard Info
  if (t.hazard_light) {
    alerts.push({
      id: 'hazard_info',
      severity: 'info',
      priority: 90,
      title: 'Đèn cảnh báo nguy hiểm đang bật',
      detail: 'Cả hai đèn xi-nhan đang nhấp nháy đồng bộ.',
      dismissible: true,
    });
  }

  return alerts.sort((a, b) => a.priority - b.priority);
}
