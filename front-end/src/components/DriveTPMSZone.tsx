import React from 'react';
import {
  formatPressure,
  getTireStatus,
  getWorstTireStatus,
  hasAnyDoorOpen,
} from '../engine/alertEngine';
import type {
  GearPosition,
  MetricStatus,
  PressureUnit,
  TireKey,
  VehicleTelemetry,
} from '../types/telemetry';
import { ParkingBrakeIcon } from './AutomotiveIcons';

interface DriveTPMSZoneProps {
  telemetry: VehicleTelemetry;
  pressureUnit: PressureUnit;
  onChangeUnit: (unit: PressureUnit) => void;
}

const GEARS: GearPosition[] = ['P', 'R', 'N', 'D'];
const MAX_SPEED = 240;

function statusStrokeColor(status: MetricStatus): string {
  if (status === 'critical') return '#ef4444';
  if (status === 'warning') return '#f59e0b';
  return '#38bdf8';
}

function statusFillColor(status: MetricStatus): string {
  if (status === 'critical') return 'rgba(239, 68, 68, 0.38)';
  if (status === 'warning') return 'rgba(245, 158, 11, 0.34)';
  return 'rgba(56, 189, 248, 0.16)';
}

export const DriveTPMSZone: React.FC<DriveTPMSZoneProps> = ({
  telemetry,
  pressureUnit,
  onChangeUnit,
}) => {
  const speed = Math.min(MAX_SPEED, Math.max(0, telemetry.speed_sim));
  const speedPct = (speed / MAX_SPEED) * 100;

  const flStatus = getTireStatus(telemetry.tpms.fl);
  const frStatus = getTireStatus(telemetry.tpms.fr);
  const rlStatus = getTireStatus(telemetry.tpms.rl);
  const rrStatus = getTireStatus(telemetry.tpms.rr);
  const worstTpms = getWorstTireStatus(telemetry.tpms);

  const anyDoorOpen = hasAnyDoorOpen(telemetry.doors, telemetry.door_alert);
  const doorDanger =
    anyDoorOpen &&
    (telemetry.speed_sim > 0 ||
      telemetry.gear_position === 'D' ||
      telemetry.gear_position === 'R');
  const doorColor = doorDanger ? '#ef4444' : '#f59e0b';

  const showDoorFL =
    telemetry.doors.fl ||
    (telemetry.door_alert && !telemetry.doors.fr && !telemetry.doors.rl && !telemetry.doors.rr);
  const openDoorList = (['fl', 'fr', 'rl', 'rr'] as TireKey[])
    .filter((k) => (k === 'fl' ? showDoorFL : telemetry.doors[k]))
    .map((k) => k.toUpperCase());

  const renderTireCard = (key: TireKey, label: string, alignRight: boolean) => {
    const psi = telemetry.tpms[key];
    const status = getTireStatus(psi);
    return (
      <div
        className={`tpms-readout ${status} ${alignRight ? 'align-right' : ''}`}
        aria-label={`Lốp ${label} ${formatPressure(psi, pressureUnit)} ${pressureUnit}`}
      >
        <span className="tpms-pos">{label}</span>
        <span className="tpms-val tabular">{formatPressure(psi, pressureUnit)}</span>
        <span className="tpms-unit-sub tabular">{pressureUnit}</span>
      </div>
    );
  };

  return (
    <section
      className="cluster-zone drive-tpms-zone"
      aria-label="Tốc độ, áp suất 4 lốp, vị trí số và phanh đỗ"
    >
      {/* Top: Speedometer Hero */}
      <div className="speed-hero">
        <svg className="speed-arc-svg" viewBox="0 0 340 54" aria-hidden="true">
          <path
            d="M 20 46 Q 170 -8 320 46"
            fill="none"
            stroke="#172233"
            strokeWidth="7"
            strokeLinecap="round"
            pathLength={100}
          />
          {speed > 0 && (
            <path
              d="M 20 46 Q 170 -8 320 46"
              fill="none"
              stroke={speed >= 160 ? '#f59e0b' : '#38bdf8'}
              strokeWidth="7"
              strokeLinecap="round"
              pathLength={100}
              strokeDasharray={`${speedPct} 100`}
            />
          )}
        </svg>

        <div className="speed-readout-row">
          <span className="speed-number tabular">{Math.round(speed)}</span>
          <span className="speed-unit">km/h</span>
        </div>
      </div>

      {/* Middle: 4-Tire TPMS + Top-Down Chassis */}
      <div className="tpms-section">
        <div className="zone-heading tpms-heading">
          <div className="tpms-title-group">
            <span>Áp suất 4 lốp (TPMS)</span>
            <span className={`tpms-status-badge ${worstTpms}`}>
              {worstTpms === 'critical'
                ? 'Nguy hiểm'
                : worstTpms === 'warning'
                  ? 'Cần kiểm tra'
                  : 'Chuẩn 30–36 PSI'}
            </span>
          </div>

          <div className="tpms-header-right">
            <span
              className={`door-status-pill ${anyDoorOpen ? (doorDanger ? 'critical' : 'warning') : 'ok'}`}
            >
              {anyDoorOpen ? `Cửa mở: ${openDoorList.join(', ')}` : 'Cửa: OK'}
            </span>
            <div className="unit-toggle" role="group" aria-label="Đơn vị áp suất lốp">
              <button
                type="button"
                className={pressureUnit === 'PSI' ? 'active' : ''}
                onClick={() => onChangeUnit('PSI')}
              >
                PSI
              </button>
              <button
                type="button"
                className={pressureUnit === 'BAR' ? 'active' : ''}
                onClick={() => onChangeUnit('BAR')}
              >
                BAR
              </button>
            </div>
          </div>
        </div>

        <div className="tpms-stage">
          <div className="tpms-col">
            {renderTireCard('fl', 'Trước trái (FL)', false)}
            {renderTireCard('rl', 'Sau trái (RL)', false)}
          </div>

          <svg className="chassis-svg" viewBox="0 0 140 250" role="img" aria-label="Sơ đồ khung xe và 4 bánh">
            {/* Axles */}
            <line x1="28" y1="62" x2="112" y2="62" stroke="#1e293b" strokeWidth="2" />
            <line x1="28" y1="188" x2="112" y2="188" stroke="#1e293b" strokeWidth="2" />
            <line x1="70" y1="62" x2="70" y2="188" stroke="#162032" strokeWidth="2" strokeDasharray="4 4" />

            {/* Vehicle body */}
            <path
              d="M 46 22 C 55 13 85 13 94 22 L 102 44 C 106 58 106 188 102 204 L 94 228 C 85 236 55 236 46 228 L 38 204 C 34 188 34 58 38 44 Z"
              fill="#0b111c"
              stroke="#334155"
              strokeWidth="2"
            />

            {/* Windshield & Rear Window */}
            <path
              d="M 47 68 Q 70 57 93 68 L 89 92 Q 70 86 51 92 Z"
              fill="#132033"
              stroke="#2a3b55"
              strokeWidth="1.2"
            />
            <path
              d="M 52 162 Q 70 168 88 162 L 91 186 Q 70 194 49 186 Z"
              fill="#132033"
              stroke="#2a3b55"
              strokeWidth="1.2"
            />

            {/* Roof cabin */}
            <rect
              x="51"
              y="94"
              width="38"
              height="66"
              rx="6"
              fill="#0e1624"
              stroke="#1e293b"
              strokeWidth="1.2"
            />

            {/* 4 Tires */}
            <rect
              x="17"
              y="42"
              width="14"
              height="40"
              rx="4"
              fill={statusFillColor(flStatus)}
              stroke={statusStrokeColor(flStatus)}
              strokeWidth="2"
            />
            <rect
              x="109"
              y="42"
              width="14"
              height="40"
              rx="4"
              fill={statusFillColor(frStatus)}
              stroke={statusStrokeColor(frStatus)}
              strokeWidth="2"
            />
            <rect
              x="17"
              y="168"
              width="14"
              height="40"
              rx="4"
              fill={statusFillColor(rlStatus)}
              stroke={statusStrokeColor(rlStatus)}
              strokeWidth="2"
            />
            <rect
              x="109"
              y="168"
              width="14"
              height="40"
              rx="4"
              fill={statusFillColor(rrStatus)}
              stroke={statusStrokeColor(rrStatus)}
              strokeWidth="2"
            />

            {/* 4-Door Status Overlay: Closed (OK emerald) vs Open (angled amber/crimson) */}
            {/* Front-Left Door */}
            {showDoorFL ? (
              <g>
                <path d="M 35 88 L 15 114 L 35 118 Z" fill={doorDanger ? 'rgba(239,68,68,0.22)' : 'rgba(245,158,11,0.22)'} />
                <path d="M 35 88 L 15 114" stroke={doorColor} strokeWidth="3.2" strokeLinecap="round" />
              </g>
            ) : (
              <line x1="34" y1="90" x2="34" y2="118" stroke="#22c55e" strokeWidth="3" strokeLinecap="round" opacity="0.85" />
            )}

            {/* Front-Right Door */}
            {telemetry.doors.fr ? (
              <g>
                <path d="M 105 88 L 125 114 L 105 118 Z" fill={doorDanger ? 'rgba(239,68,68,0.22)' : 'rgba(245,158,11,0.22)'} />
                <path d="M 105 88 L 125 114" stroke={doorColor} strokeWidth="3.2" strokeLinecap="round" />
              </g>
            ) : (
              <line x1="106" y1="90" x2="106" y2="118" stroke="#22c55e" strokeWidth="3" strokeLinecap="round" opacity="0.85" />
            )}

            {/* Rear-Left Door */}
            {telemetry.doors.rl ? (
              <g>
                <path d="M 35 128 L 15 154 L 35 158 Z" fill={doorDanger ? 'rgba(239,68,68,0.22)' : 'rgba(245,158,11,0.22)'} />
                <path d="M 35 128 L 15 154" stroke={doorColor} strokeWidth="3.2" strokeLinecap="round" />
              </g>
            ) : (
              <line x1="34" y1="130" x2="34" y2="158" stroke="#22c55e" strokeWidth="3" strokeLinecap="round" opacity="0.85" />
            )}

            {/* Rear-Right Door */}
            {telemetry.doors.rr ? (
              <g>
                <path d="M 105 128 L 125 154 L 105 158 Z" fill={doorDanger ? 'rgba(239,68,68,0.22)' : 'rgba(245,158,11,0.22)'} />
                <path d="M 105 128 L 125 154" stroke={doorColor} strokeWidth="3.2" strokeLinecap="round" />
              </g>
            ) : (
              <line x1="106" y1="130" x2="106" y2="158" stroke="#22c55e" strokeWidth="3" strokeLinecap="round" opacity="0.85" />
            )}

            {/* Subtle Center Cabin Door-OK / Alert Label */}
            <text
              x="70"
              y="131"
              textAnchor="middle"
              fill={anyDoorOpen ? doorColor : '#22c55e'}
              fontSize="10.5"
              fontFamily="var(--font-mono)"
              fontWeight="700"
              letterSpacing="0.04em"
            >
              {anyDoorOpen ? 'OPEN' : 'OK'}
            </text>
          </svg>

          <div className="tpms-col">
            {renderTireCard('fr', 'Trước phải (FR)', true)}
            {renderTireCard('rr', 'Sau phải (RR)', true)}
          </div>
        </div>
      </div>

      {/* Bottom: Gear Selector & Parking Brake */}
      <div className="drive-control-strip" aria-label="Vị trí số và phanh đỗ">
        <div className="gear-rail" role="status" aria-label={`Đang ở số ${telemetry.gear_position}`}>
          {GEARS.map((gear) => {
            const isActive = telemetry.gear_position === gear;
            return (
              <span
                key={gear}
                className={`gear-pill ${isActive ? `active gear-${gear}` : ''}`}
              >
                {gear}
              </span>
            );
          })}
        </div>

        <div
          className={`epb-badge ${telemetry.parking_brake ? 'engaged' : ''}`}
          role="status"
          aria-label={telemetry.parking_brake ? 'Phanh đỗ đang kéo' : 'Phanh đỗ đã nhả'}
        >
          <ParkingBrakeIcon size={18} />
          <span>{telemetry.parking_brake ? 'Phanh đỗ: Kéo' : 'Phanh đỗ: Nhả'}</span>
        </div>
      </div>
    </section>
  );
};
