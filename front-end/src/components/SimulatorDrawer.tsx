import React from 'react';
import { resolvePresetTelemetry, SCENARIO_PRESETS } from '../engine/presets';
import type { GearPosition, TireKey, VehicleTelemetry } from '../types/telemetry';

interface SimulatorDrawerProps {
  open: boolean;
  onToggleOpen: () => void;
  telemetry: VehicleTelemetry;
  onPatch: (patch: Partial<VehicleTelemetry>) => void;
  onToggleDoor: (door: TireKey) => void;
  onSetTirePressure: (tire: TireKey, psi: number) => void;
}

const GEARS: GearPosition[] = ['P', 'R', 'N', 'D'];

export const SimulatorDrawer: React.FC<SimulatorDrawerProps> = ({
  open,
  onToggleOpen,
  telemetry,
  onPatch,
  onToggleDoor,
  onSetTirePressure,
}) => {
  const handleGearSelect = (gear: GearPosition) => {
    const patch: Partial<VehicleTelemetry> = { gear_position: gear };
    if (gear === 'P' || gear === 'N') {
      patch.speed_sim = 0;
      patch.rpm_sim = 850;
    }
    onPatch(patch);
  };

  return (
    <section className="sim-drawer" aria-label="Bảng giả lập tín hiệu xe">
      <button
        type="button"
        className="sim-header"
        onClick={onToggleOpen}
        aria-expanded={open}
      >
        <span>
          {open ? '▾' : '▸'} Bảng giả lập tín hiệu (S32K144 / Telemetry Simulator)
        </span>
        <span className="sim-header-meta">
          Phím tắt: 1-4 (P/R/N/D), B (Phanh tay), [ ] (Xi-nhan), H (Hazard)
        </span>
      </button>

      {open && (
        <div className="sim-body">
          {/* Quick Scenario Presets */}
          <div className="preset-row" role="group" aria-label="Kịch bản kiểm thử nhanh">
            <span style={{ fontSize: '0.8rem', color: 'var(--secondary-readout)', fontWeight: 500 }}>
              Kịch bản nhanh:
            </span>
            {SCENARIO_PRESETS.map((preset) => (
              <button
                key={preset.id}
                type="button"
                className="preset-chip"
                title={preset.description}
                onClick={() => onPatch(resolvePresetTelemetry(preset))}
              >
                {preset.label}
              </button>
            ))}
          </div>

          <div className="sim-grid">
            {/* Group 1: Speed, RPM, Gear, EPB */}
            <div className="sim-group">
              <div className="sim-group-title">Vận hành, Vị trí số & Phanh tay</div>

              <div className="gear-btn-row" role="group" aria-label="Chọn vị trí số">
                {GEARS.map((g) => (
                  <button
                    key={g}
                    type="button"
                    className={`sim-toggle-btn ${
                      telemetry.gear_position === g
                        ? g === 'R'
                          ? 'active-amber'
                          : 'active'
                        : ''
                    }`}
                    onClick={() => handleGearSelect(g)}
                  >
                    {g}
                  </button>
                ))}
              </div>

              <button
                type="button"
                className={`sim-toggle-btn ${telemetry.parking_brake ? 'active-crimson' : ''}`}
                onClick={() => onPatch({ parking_brake: !telemetry.parking_brake })}
              >
                Phanh đỗ (EPB): {telemetry.parking_brake ? 'Đang kéo' : 'Đã nhả'}
              </button>

              <label className="sim-slider-field">
                <span className="sim-slider-label">
                  <span>speed_sim</span>
                  <span className="tabular">{Math.round(telemetry.speed_sim)} km/h</span>
                </span>
                <input
                  type="range"
                  min={0}
                  max={240}
                  step={1}
                  value={telemetry.speed_sim}
                  onChange={(e) => onPatch({ speed_sim: Number(e.target.value) })}
                />
              </label>

              <label className="sim-slider-field">
                <span className="sim-slider-label">
                  <span>rpm_sim</span>
                  <span className="tabular">{Math.round(telemetry.rpm_sim)} RPM</span>
                </span>
                <input
                  type="range"
                  min={0}
                  max={8000}
                  step={50}
                  value={telemetry.rpm_sim}
                  onChange={(e) => onPatch({ rpm_sim: Number(e.target.value) })}
                />
              </label>
            </div>

            {/* Group 2: Fuel, Coolant Temp, Battery */}
            <div className="sim-group">
              <div className="sim-group-title">Nhiên liệu, Nhiệt độ & Ắc quy</div>

              <label className="sim-slider-field">
                <span className="sim-slider-label">
                  <span>fuel_sim</span>
                  <span className="tabular">{Math.round(telemetry.fuel_sim)}%</span>
                </span>
                <input
                  type="range"
                  min={0}
                  max={100}
                  step={1}
                  value={telemetry.fuel_sim}
                  onChange={(e) => onPatch({ fuel_sim: Number(e.target.value) })}
                />
              </label>

              <label className="sim-slider-field">
                <span className="sim-slider-label">
                  <span>coolant_temp_sim</span>
                  <span className="tabular">{Math.round(telemetry.coolant_temp_sim)}°C</span>
                </span>
                <input
                  type="range"
                  min={50}
                  max={130}
                  step={1}
                  value={telemetry.coolant_temp_sim}
                  onChange={(e) => onPatch({ coolant_temp_sim: Number(e.target.value) })}
                />
              </label>

              <label className="sim-slider-field">
                <span className="sim-slider-label">
                  <span>batteries</span>
                  <span className="tabular">{telemetry.batteries.toFixed(1)} V</span>
                </span>
                <input
                  type="range"
                  min={10}
                  max={15.5}
                  step={0.1}
                  value={telemetry.batteries}
                  onChange={(e) => onPatch({ batteries: Number(e.target.value) })}
                />
              </label>
            </div>

            {/* Group 3: Lighting & Safety Alerts */}
            <div className="sim-group">
              <div className="sim-group-title">Đèn tín hiệu & Cảnh báo an toàn</div>

              <div className="sim-toggle-grid">
                <button
                  type="button"
                  className={`sim-toggle-btn ${telemetry.turn_left ? 'active-emerald' : ''}`}
                  onClick={() =>
                    onPatch({
                      turn_left: !telemetry.turn_left,
                      turn_right: false,
                    })
                  }
                >
                  Xi-nhan trái
                </button>
                <button
                  type="button"
                  className={`sim-toggle-btn ${telemetry.turn_right ? 'active-emerald' : ''}`}
                  onClick={() =>
                    onPatch({
                      turn_right: !telemetry.turn_right,
                      turn_left: false,
                    })
                  }
                >
                  Xi-nhan phải
                </button>
                <button
                  type="button"
                  className={`sim-toggle-btn ${telemetry.hazard_light ? 'active-crimson' : ''}`}
                  onClick={() => onPatch({ hazard_light: !telemetry.hazard_light })}
                >
                  Đèn Hazard
                </button>
                <button
                  type="button"
                  className={`sim-toggle-btn ${telemetry.seat_belt_alert ? 'active-amber' : ''}`}
                  onClick={() => onPatch({ seat_belt_alert: !telemetry.seat_belt_alert })}
                >
                  Dây an toàn
                </button>
              </div>

              <div className="sim-group-title" style={{ marginTop: 4 }}>
                Cửa xe (door_alert)
              </div>
              <div className="sim-toggle-grid">
                {(['fl', 'fr', 'rl', 'rr'] as TireKey[]).map((door) => (
                  <button
                    key={door}
                    type="button"
                    className={`sim-toggle-btn ${telemetry.doors[door] ? 'active-amber' : ''}`}
                    onClick={() => onToggleDoor(door)}
                  >
                    Cửa {door.toUpperCase()}
                  </button>
                ))}
              </div>
            </div>

            {/* Group 4: 4-Tire Pressure (TPMS) */}
            <div className="sim-group">
              <div className="sim-group-title">Áp suất 4 lốp (TPMS — PSI)</div>

              {(['fl', 'fr', 'rl', 'rr'] as TireKey[]).map((tire) => (
                <label key={tire} className="sim-slider-field">
                  <span className="sim-slider-label">
                    <span>Lốp {tire.toUpperCase()}</span>
                    <span className="tabular">{Math.round(telemetry.tpms[tire])} PSI</span>
                  </span>
                  <input
                    type="range"
                    min={15}
                    max={45}
                    step={1}
                    value={telemetry.tpms[tire]}
                    onChange={(e) => onSetTirePressure(tire, Number(e.target.value))}
                  />
                </label>
              ))}
            </div>
          </div>
        </div>
      )}
    </section>
  );
};
