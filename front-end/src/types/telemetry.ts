export type GearPosition = 'P' | 'R' | 'N' | 'D';

export type TireKey = 'fl' | 'fr' | 'rl' | 'rr';

export type PressureUnit = 'PSI' | 'BAR';

export type MetricStatus = 'normal' | 'warning' | 'critical';

export type AlertSeverity = 'critical' | 'warning' | 'info';

export interface DoorState {
  fl: boolean;
  fr: boolean;
  rl: boolean;
  rr: boolean;
}

export interface TirePressureState {
  fl: number; // PSI
  fr: number; // PSI
  rl: number; // PSI
  rr: number; // PSI
}

export interface VehicleTelemetry {
  // Original diagram signals
  turn_left: boolean;
  turn_right: boolean;
  hazard_light: boolean;
  speed_sim: number; // 0 - 240 km/h
  fuel_sim: number; // 0 - 100 %
  door_alert: boolean; // master door alert (synced with doors)
  doors: DoorState;
  seat_belt_alert: boolean; // true = unfastened alert active
  rpm_sim: number; // 0 - 8000 RPM
  batteries: number; // 10.0 - 15.5 V

  // Extended signals
  gear_position: GearPosition;
  parking_brake: boolean; // true = EPB engaged
  coolant_temp_sim: number; // 50 - 130 °C
  tpms: TirePressureState;
}

export interface AlertItem {
  id: string;
  severity: AlertSeverity;
  priority: number; // Lower number = higher priority
  title: string;
  detail: string;
  dismissible: boolean;
}

export const DEFAULT_TELEMETRY: VehicleTelemetry = {
  turn_left: false,
  turn_right: false,
  hazard_light: false,
  speed_sim: 0,
  fuel_sim: 72,
  door_alert: false,
  doors: { fl: false, fr: false, rl: false, rr: false },
  seat_belt_alert: false,
  rpm_sim: 850,
  batteries: 13.8,
  gear_position: 'P',
  parking_brake: true,
  coolant_temp_sim: 88,
  tpms: {
    fl: 33,
    fr: 33,
    rl: 32,
    rr: 32,
  },
};

export function applyTelemetryPatch(
  prev: VehicleTelemetry,
  patch: Partial<VehicleTelemetry>,
): VehicleTelemetry {
  let nextDoors: DoorState;
  if (patch.doors) {
    nextDoors = { ...prev.doors, ...patch.doors };
  } else if (typeof patch.door_alert === 'boolean' && !patch.door_alert) {
    nextDoors = { fl: false, fr: false, rl: false, rr: false };
  } else {
    nextDoors = { ...prev.doors };
  }

  const nextTpms: TirePressureState = patch.tpms
    ? { ...prev.tpms, ...patch.tpms }
    : { ...prev.tpms };

  const anyDoor = nextDoors.fl || nextDoors.fr || nextDoors.rl || nextDoors.rr;
  const nextDoorAlert =
    typeof patch.door_alert === 'boolean' ? patch.door_alert : anyDoor;

  return {
    ...prev,
    ...patch,
    doors: nextDoors,
    tpms: nextTpms,
    door_alert: nextDoorAlert,
  };
}
