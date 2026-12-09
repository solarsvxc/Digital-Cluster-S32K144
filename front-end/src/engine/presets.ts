import {
  applyTelemetryPatch,
  DEFAULT_TELEMETRY,
  type VehicleTelemetry,
} from '../types/telemetry.ts';

export interface ScenarioPreset {
  id: string;
  label: string;
  description: string;
  patch: Partial<VehicleTelemetry>;
}

export function resolvePresetTelemetry(preset: ScenarioPreset): VehicleTelemetry {
  return applyTelemetryPatch(DEFAULT_TELEMETRY, preset.patch);
}

export const SCENARIO_PRESETS: ScenarioPreset[] = [
  {
    id: 'parked_ready',
    label: 'Đỗ xe chuẩn',
    description: 'Số P, phanh đỗ bật, thông số ổn định',
    patch: {
      gear_position: 'P',
      parking_brake: true,
      speed_sim: 0,
      rpm_sim: 850,
      fuel_sim: 72,
      coolant_temp_sim: 88,
      batteries: 13.8,
      turn_left: false,
      turn_right: false,
      hazard_light: false,
      seat_belt_alert: false,
      door_alert: false,
      doors: { fl: false, fr: false, rl: false, rr: false },
      tpms: { fl: 33, fr: 33, rl: 32, rr: 32 },
    },
  },
  {
    id: 'highway_cruise',
    label: 'Chạy cao tốc',
    description: 'Số D, 108 km/h, 2650 RPM, phanh nhả',
    patch: {
      gear_position: 'D',
      parking_brake: false,
      speed_sim: 108,
      rpm_sim: 2650,
      fuel_sim: 64,
      coolant_temp_sim: 92,
      batteries: 14.1,
      turn_left: false,
      turn_right: false,
      hazard_light: false,
      seat_belt_alert: false,
      door_alert: false,
      doors: { fl: false, fr: false, rl: false, rr: false },
      tpms: { fl: 34, fr: 34, rl: 33, rr: 33 },
    },
  },
  {
    id: 'low_fuel_warn',
    label: 'Nhiên liệu thấp',
    description: 'Nhiên liệu 11%, lốp sau trái 28 PSI',
    patch: {
      gear_position: 'D',
      parking_brake: false,
      speed_sim: 62,
      rpm_sim: 1950,
      fuel_sim: 11,
      coolant_temp_sim: 91,
      batteries: 13.9,
      seat_belt_alert: false,
      door_alert: false,
      doors: { fl: false, fr: false, rl: false, rr: false },
      tpms: { fl: 33, fr: 33, rl: 28, rr: 32 },
    },
  },
  {
    id: 'engine_overheat',
    label: 'Quá nhiệt động cơ',
    description: 'Nước làm mát 121°C, vòng tua cao',
    patch: {
      gear_position: 'D',
      parking_brake: false,
      speed_sim: 78,
      rpm_sim: 4200,
      coolant_temp_sim: 121,
      fuel_sim: 45,
      batteries: 13.7,
      hazard_light: true,
    },
  },
  {
    id: 'flat_tire_rl',
    label: 'Xịt lốp sau trái',
    description: 'RL tụt xuống 21 PSI, cảnh báo P1',
    patch: {
      gear_position: 'D',
      parking_brake: false,
      speed_sim: 54,
      rpm_sim: 1800,
      coolant_temp_sim: 90,
      tpms: { fl: 33, fr: 33, rl: 21, rr: 32 },
    },
  },
  {
    id: 'epb_fault',
    label: 'Quên nhả phanh tay',
    description: 'Số D + chạy 36 km/h khi phanh đỗ đang kéo',
    patch: {
      gear_position: 'D',
      parking_brake: true,
      speed_sim: 36,
      rpm_sim: 2400,
      seat_belt_alert: true,
      coolant_temp_sim: 94,
    },
  },
];
