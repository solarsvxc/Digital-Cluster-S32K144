import React from 'react';
import { getBatteryStatus, getCoolantStatus, getFuelStatus } from '../engine/alertEngine';
import type { VehicleTelemetry } from '../types/telemetry';
import { BatteryIcon, CoolantTempIcon, FuelIcon } from './AutomotiveIcons';

interface PowertrainZoneProps {
  telemetry: VehicleTelemetry;
}

const MAX_RPM = 8000;
const START_ANGLE = 135; // degrees
const SWEEP_ANGLE = 270; // degrees
const FUEL_SEGMENTS = 6;

function polarToCartesian(cx: number, cy: number, r: number, angleDeg: number) {
  const rad = (angleDeg * Math.PI) / 180;
  return {
    x: cx + r * Math.cos(rad),
    y: cy + r * Math.sin(rad),
  };
}

function describeArc(
  cx: number,
  cy: number,
  r: number,
  startDeg: number,
  endDeg: number,
): string {
  const start = polarToCartesian(cx, cy, r, startDeg);
  const end = polarToCartesian(cx, cy, r, endDeg);
  const largeArc = endDeg - startDeg > 180 ? 1 : 0;
  return `M ${start.x.toFixed(2)} ${start.y.toFixed(2)} A ${r} ${r} 0 ${largeArc} 1 ${end.x.toFixed(2)} ${end.y.toFixed(2)}`;
}

export const PowertrainZone: React.FC<PowertrainZoneProps> = ({ telemetry }) => {
  const rpmClamped = Math.min(MAX_RPM, Math.max(0, telemetry.rpm_sim));
  const rpmRatio = rpmClamped / MAX_RPM;
  const currentAngle = START_ANGLE + rpmRatio * SWEEP_ANGLE;
  const redlineStartAngle = START_ANGLE + (6500 / MAX_RPM) * SWEEP_ANGLE;
  const isRedline = rpmClamped >= 6500;

  const cx = 120;
  const cy = 115;
  const radius = 88;

  const trackPath = describeArc(cx, cy, radius, START_ANGLE, START_ANGLE + SWEEP_ANGLE);
  const redlinePath = describeArc(cx, cy, radius, redlineStartAngle, START_ANGLE + SWEEP_ANGLE);
  const activePath =
    rpmClamped > 20
      ? describeArc(cx, cy, radius, START_ANGLE, Math.max(START_ANGLE + 1, currentAngle))
      : '';

  const coolantStatus = getCoolantStatus(telemetry.coolant_temp_sim);
  const batteryStatus = getBatteryStatus(telemetry.batteries);

  const fuelPct = Math.min(100, Math.max(0, telemetry.fuel_sim));
  const fuelStatus = getFuelStatus(fuelPct);
  const filledFuelBlocks =
    fuelPct <= 0 ? 0 : Math.min(FUEL_SEGMENTS, Math.max(1, Math.ceil((fuelPct / 100) * FUEL_SEGMENTS)));

  return (
    <section className="cluster-zone powertrain-zone" aria-label="Động cơ và năng lượng">
      <div>
        <div className="zone-heading">
          <span>Vòng tua động cơ</span>
          <span className="tabular" style={{ fontSize: '0.76rem', color: 'var(--muted-label)' }}>
            ×1000 RPM
          </span>
        </div>

        <div className="rpm-gauge-wrap">
          <svg
            className="rpm-svg"
            viewBox="0 0 240 205"
            role="img"
            aria-label={`Vòng tua ${Math.round(rpmClamped)} RPM`}
          >
            {/* Base track */}
            <path
              d={trackPath}
              fill="none"
              stroke="#172233"
              strokeWidth="12"
              strokeLinecap="butt"
            />

            {/* Redline zone indicator */}
            <path
              d={redlinePath}
              fill="none"
              stroke="rgba(239, 68, 68, 0.35)"
              strokeWidth="12"
              strokeLinecap="butt"
            />

            {/* Active RPM sweep */}
            {activePath && (
              <path
                d={activePath}
                fill="none"
                stroke={isRedline ? '#ef4444' : '#38bdf8'}
                strokeWidth="12"
                strokeLinecap="butt"
              />
            )}

            {/* Major ticks 0..8 */}
            {Array.from({ length: 9 }, (_, i) => {
              const angle = START_ANGLE + (i / 8) * SWEEP_ANGLE;
              const inner = polarToCartesian(cx, cy, radius - 14, angle);
              const outer = polarToCartesian(cx, cy, radius - 6, angle);
              const labelPos = polarToCartesian(cx, cy, radius - 26, angle);
              const tickInRedline = i >= 7;

              return (
                <g key={i}>
                  <line
                    x1={inner.x}
                    y1={inner.y}
                    x2={outer.x}
                    y2={outer.y}
                    stroke={tickInRedline ? '#ef4444' : '#475569'}
                    strokeWidth="2"
                  />
                  <text
                    x={labelPos.x}
                    y={labelPos.y + 4}
                    textAnchor="middle"
                    fill={tickInRedline ? '#f87171' : '#94a3b8'}
                    fontSize="11"
                    fontFamily="var(--font-mono)"
                    fontWeight="600"
                  >
                    {i}
                  </text>
                </g>
              );
            })}

            {/* Center digital RPM readout */}
            <text
              x={cx}
              y={cy + 8}
              textAnchor="middle"
              fill={isRedline ? '#fca5a5' : '#f8fafc'}
              fontSize="30"
              fontFamily="var(--font-mono)"
              fontWeight="700"
            >
              {Math.round(rpmClamped)}
            </text>
            <text
              x={cx}
              y={cy + 27}
              textAnchor="middle"
              fill="#64748b"
              fontSize="11"
              fontFamily="var(--font-sans)"
              fontWeight="500"
            >
              RPM
            </text>
          </svg>
        </div>
      </div>

      {/* Bottom Powertrain Telemetry: 6-block Fuel + Numeric Temp & Battery */}
      <div className="secondary-meters">
        {/* 6-Block Fuel Gauge */}
        <div className="fuel-block-panel" aria-label={`Nhiên liệu ${filledFuelBlocks}/6 vạch`}>
          <div className="meter-header">
            <span className={`meter-label ${fuelStatus}`}>
              <FuelIcon size={16} />
              Nhiên liệu
            </span>
          </div>

          <div className="fuel-blocks-row" role="meter" aria-valuemin={0} aria-valuemax={FUEL_SEGMENTS} aria-valuenow={filledFuelBlocks}>
            {Array.from({ length: FUEL_SEGMENTS }, (_, idx) => {
              const isLit = idx < filledFuelBlocks;
              const blockState = isLit
                ? fuelStatus === 'critical'
                  ? 'critical'
                  : fuelStatus === 'warning'
                    ? 'warning'
                    : 'lit'
                : '';
              return <span key={idx} className={`fuel-block ${blockState}`} />;
            })}
          </div>

          <div className="meter-scale tabular">
            <span style={{ color: fuelStatus !== 'normal' ? 'var(--iso-amber)' : undefined }}>E</span>
            <span>F</span>
          </div>
        </div>

        {/* Numeric-only Color-Coded Readouts: Coolant Temp & Battery */}
        <div className="numeric-readout-grid">
          <div
            className={`numeric-tile ${coolantStatus}`}
            aria-label={`Nhiệt độ động cơ ${Math.round(telemetry.coolant_temp_sim)}°C`}
          >
            <span className="numeric-tile-label">
              <CoolantTempIcon size={17} />
              Nhiệt độ động cơ
            </span>
            <span className="numeric-tile-value tabular">
              {Math.round(telemetry.coolant_temp_sim)}
              <span className="numeric-tile-unit">°C</span>
            </span>
          </div>

          <div
            className={`numeric-tile ${batteryStatus}`}
            aria-label={`Điện áp ắc quy ${telemetry.batteries.toFixed(1)} V`}
          >
            <span className="numeric-tile-label">
              <BatteryIcon size={17} />
              Ắc quy
            </span>
            <span className="numeric-tile-value tabular">
              {telemetry.batteries.toFixed(1)}
              <span className="numeric-tile-unit">V</span>
            </span>
          </div>
        </div>
      </div>
    </section>
  );
};
