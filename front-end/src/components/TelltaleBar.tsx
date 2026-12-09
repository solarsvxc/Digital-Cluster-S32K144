import React from 'react';
import {
  getBatteryStatus,
  getCoolantStatus,
  getFuelStatus,
  getWorstTireStatus,
  hasAnyDoorOpen,
} from '../engine/alertEngine';
import type { VehicleTelemetry } from '../types/telemetry';
import {
  BatteryIcon,
  CoolantTempIcon,
  DoorOpenIcon,
  FuelIcon,
  HazardIcon,
  ParkingBrakeIcon,
  SeatbeltIcon,
  TpmsIcon,
  TurnLeftIcon,
  TurnRightIcon,
} from './AutomotiveIcons';

interface TelltaleBarProps {
  telemetry: VehicleTelemetry;
  blinkOn: boolean;
}

export const TelltaleBar: React.FC<TelltaleBarProps> = ({ telemetry, blinkOn }) => {
  const leftActive = (telemetry.turn_left || telemetry.hazard_light) && blinkOn;
  const rightActive = (telemetry.turn_right || telemetry.hazard_light) && blinkOn;

  const doorOpen = hasAnyDoorOpen(telemetry.doors, telemetry.door_alert);
  const doorSeverity =
    doorOpen && (telemetry.speed_sim > 0 || telemetry.gear_position === 'D' || telemetry.gear_position === 'R')
      ? 'critical'
      : doorOpen
        ? 'amber'
        : '';

  const seatbeltSeverity =
    telemetry.seat_belt_alert && telemetry.speed_sim >= 15
      ? 'critical'
      : telemetry.seat_belt_alert
        ? 'amber'
        : '';

  const fuelStatus = getFuelStatus(telemetry.fuel_sim);
  const fuelClass = fuelStatus === 'critical' ? 'critical' : fuelStatus === 'warning' ? 'amber' : '';

  const coolantStatus = getCoolantStatus(telemetry.coolant_temp_sim);
  const coolantClass =
    coolantStatus === 'critical' ? 'critical' : coolantStatus === 'warning' ? 'amber' : '';

  const battStatus = getBatteryStatus(telemetry.batteries);
  const battClass = battStatus === 'critical' ? 'critical' : battStatus === 'warning' ? 'amber' : '';

  const tpmsStatus = getWorstTireStatus(telemetry.tpms);
  const tpmsClass = tpmsStatus === 'critical' ? 'critical' : tpmsStatus === 'warning' ? 'amber' : '';

  const epbClass = telemetry.parking_brake ? 'critical' : '';
  const hazardClass = telemetry.hazard_light
    ? `critical ${blinkOn ? '' : 'dim-flash'}`
    : '';

  return (
    <header className="telltale-bar" aria-label="Đèn báo trạng thái cụm đồng hồ">
      <div
        className={`turn-indicator ${leftActive ? 'lit' : ''}`}
        title="Xi-nhan trái"
        aria-label={leftActive ? 'Xi-nhan trái đang sáng' : 'Xi-nhan trái tắt'}
      >
        <TurnLeftIcon size={42} />
      </div>

      <div className="telltale-bank">
        <div
          className={`telltale-item ${seatbeltSeverity}`}
          title="Cảnh báo dây an toàn"
          aria-label={telemetry.seat_belt_alert ? 'Chưa thắt dây an toàn' : 'Dây an toàn bình thường'}
        >
          <SeatbeltIcon size={33} />
        </div>

        <div
          className={`telltale-item ${doorSeverity}`}
          title="Cảnh báo mở cửa"
          aria-label={doorOpen ? 'Cửa xe đang mở' : 'Tất cả cửa đã đóng'}
        >
          <DoorOpenIcon size={33} />
        </div>

        <div
          className={`telltale-item ${fuelClass}`}
          title="Cảnh báo nhiên liệu thấp"
          aria-label={`Nhiên liệu ${Math.round(telemetry.fuel_sim)}%`}
        >
          <FuelIcon size={30} />
        </div>

        <div
          className={`telltale-item ${coolantClass}`}
          title="Cảnh báo nhiệt độ động cơ"
          aria-label={`Nhiệt độ động cơ ${Math.round(telemetry.coolant_temp_sim)}°C`}
        >
          <CoolantTempIcon size={32} />
        </div>

        <div
          className={`telltale-item ${battClass}`}
          title="Trạng thái ắc quy"
          aria-label={`Ắc quy ${telemetry.batteries.toFixed(1)}V`}
        >
          <BatteryIcon size={32} />
        </div>

        <div
          className={`telltale-item ${tpmsClass}`}
          title="Cảnh báo áp suất lốp (TPMS)"
          aria-label={tpmsStatus === 'normal' ? 'Áp suất lốp bình thường' : 'Cảnh báo áp suất lốp'}
        >
          <TpmsIcon size={33} />
        </div>

        <div
          className={`telltale-item ${epbClass}`}
          title="Trạng thái phanh đỗ (EPB)"
          aria-label={telemetry.parking_brake ? 'Phanh đỗ đang kéo' : 'Phanh đỗ đã nhả'}
        >
          <ParkingBrakeIcon size={33} />
        </div>

        <div
          className={`telltale-item ${hazardClass}`}
          title="Đèn cảnh báo nguy hiểm (Hazard)"
          aria-label={telemetry.hazard_light ? 'Đèn Hazard đang bật' : 'Đèn Hazard tắt'}
        >
          <HazardIcon size={33} />
        </div>
      </div>

      <div
        className={`turn-indicator ${rightActive ? 'lit' : ''}`}
        title="Xi-nhan phải"
        aria-label={rightActive ? 'Xi-nhan phải đang sáng' : 'Xi-nhan phải tắt'}
      >
        <TurnRightIcon size={42} />
      </div>
    </header>
  );
};
