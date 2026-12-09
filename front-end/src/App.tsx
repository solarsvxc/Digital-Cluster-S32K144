import React, { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import { AlertBanner } from './components/AlertBanner';
import { DriveTPMSZone } from './components/DriveTPMSZone';
import { PowertrainZone } from './components/PowertrainZone';
import { SimulatorDrawer } from './components/SimulatorDrawer';
import { TelltaleBar } from './components/TelltaleBar';
import { evaluateAlerts } from './engine/alertEngine';
import { S32K144SerialBridge, type SerialStatus } from './services/serialBridge';
import {
  applyTelemetryPatch,
  DEFAULT_TELEMETRY,
  type PressureUnit,
  type TireKey,
  type VehicleTelemetry,
} from './types/telemetry';

export const App: React.FC = () => {
  const [telemetry, setTelemetry] = useState<VehicleTelemetry>(DEFAULT_TELEMETRY);
  const [pressureUnit, setPressureUnit] = useState<PressureUnit>('PSI');
  const [simOpen, setSimOpen] = useState<boolean>(true);
  const [autoDrive, setAutoDrive] = useState<boolean>(false);
  const [blinkOn, setBlinkOn] = useState<boolean>(true);

  // Alert Queue state
  const [acknowledgedIds, setAcknowledgedIds] = useState<string[]>([]);
  const [activeAlertIndex, setActiveAlertIndex] = useState<number>(0);

  // S32K144 Web Serial state
  const serialBridgeRef = useRef<S32K144SerialBridge | null>(null);
  const [serialStatus, setSerialStatus] = useState<SerialStatus>('disconnected');
  const [serialMessage, setSerialMessage] = useState<string>('Chế độ giả lập cục bộ');

  const applyPatch = useCallback((patch: Partial<VehicleTelemetry>) => {
    setTelemetry((prev) => applyTelemetryPatch(prev, patch));
  }, []);

  const handleToggleDoor = useCallback((door: TireKey) => {
    setTelemetry((prev) => {
      const nextDoors = { ...prev.doors, [door]: !prev.doors[door] };
      const anyOpen = nextDoors.fl || nextDoors.fr || nextDoors.rl || nextDoors.rr;
      return {
        ...prev,
        doors: nextDoors,
        door_alert: anyOpen,
      };
    });
  }, []);

  const handleSetTirePressure = useCallback((tire: TireKey, psi: number) => {
    setTelemetry((prev) => ({
      ...prev,
      tpms: { ...prev.tpms, [tire]: psi },
    }));
  }, []);

  // Synchronized 1.5Hz turn/hazard blinker clock (333ms toggle)
  useEffect(() => {
    const anyFlasher = telemetry.turn_left || telemetry.turn_right || telemetry.hazard_light;
    if (!anyFlasher) {
      setBlinkOn(true);
      return;
    }

    const timer = window.setInterval(() => {
      setBlinkOn((prev) => !prev);
    }, 333);

    return () => window.clearInterval(timer);
  }, [telemetry.turn_left, telemetry.turn_right, telemetry.hazard_light]);

  // Smooth Auto-Drive Demo loop
  useEffect(() => {
    if (!autoDrive) return;

    let phase = 0;
    setTelemetry((prev) => ({
      ...prev,
      gear_position: 'D',
      parking_brake: false,
    }));

    const timer = window.setInterval(() => {
      phase += 0.08;
      const targetSpeed = Math.max(0, Math.round(72 + Math.sin(phase) * 44));
      const targetRpm = Math.round(1350 + targetSpeed * 28 + Math.cos(phase * 1.6) * 260);

      setTelemetry((prev) => ({
        ...prev,
        gear_position: 'D',
        parking_brake: false,
        speed_sim: targetSpeed,
        rpm_sim: Math.min(7600, Math.max(850, targetRpm)),
        fuel_sim: Math.max(4, prev.fuel_sim - 0.03),
      }));
    }, 120);

    return () => window.clearInterval(timer);
  }, [autoDrive]);

  // Keyboard shortcuts for quick bench testing
  useEffect(() => {
    const onKeyDown = (e: KeyboardEvent) => {
      if (e.ctrlKey || e.metaKey || e.altKey) {
        return;
      }
      if (e.target instanceof HTMLInputElement || e.target instanceof HTMLTextAreaElement) {
        return;
      }

      if (e.key === '1') {
        setAutoDrive(false);
        applyPatch({ gear_position: 'P', speed_sim: 0, rpm_sim: 850 });
      } else if (e.key === '2') {
        setAutoDrive(false);
        applyPatch({ gear_position: 'R' });
      } else if (e.key === '3') {
        setAutoDrive(false);
        applyPatch({ gear_position: 'N', speed_sim: 0, rpm_sim: 850 });
      } else if (e.key === '4') {
        setAutoDrive(false);
        applyPatch({ gear_position: 'D' });
      } else if (e.key.toLowerCase() === 'b') {
        setAutoDrive(false);
        setTelemetry((prev) => ({ ...prev, parking_brake: !prev.parking_brake }));
      } else if (e.key === '[') {
        setTelemetry((prev) => ({ ...prev, turn_left: !prev.turn_left, turn_right: false }));
      } else if (e.key === ']') {
        setTelemetry((prev) => ({ ...prev, turn_right: !prev.turn_right, turn_left: false }));
      } else if (e.key.toLowerCase() === 'h') {
        setTelemetry((prev) => ({ ...prev, hazard_light: !prev.hazard_light }));
      }
    };

    window.addEventListener('keydown', onKeyDown);
    return () => window.removeEventListener('keydown', onKeyDown);
  }, [applyPatch]);

  // Evaluate priority alerts
  const allAlerts = useMemo(() => evaluateAlerts(telemetry), [telemetry]);

  // Auto-clear acknowledged IDs when their fault condition resolves
  useEffect(() => {
    const activeIds = new Set(allAlerts.map((a) => a.id));
    setAcknowledgedIds((prev) => {
      const filtered = prev.filter((id) => activeIds.has(id));
      return filtered.length === prev.length ? prev : filtered;
    });
  }, [allAlerts]);

  const visibleAlerts = useMemo(
    () => allAlerts.filter((a) => !a.dismissible || !acknowledgedIds.includes(a.id)),
    [allAlerts, acknowledgedIds],
  );

  const acknowledgedCount = allAlerts.length - visibleAlerts.length;

  useEffect(() => {
    if (activeAlertIndex >= visibleAlerts.length) {
      setActiveAlertIndex(0);
    }
  }, [activeAlertIndex, visibleAlerts.length]);

  const handleAcknowledgeAlert = (id: string) => {
    setAcknowledgedIds((prev) => (prev.includes(id) ? prev : [...prev, id]));
  };

  const handleCycleAlert = () => {
    if (visibleAlerts.length > 1) {
      setActiveAlertIndex((prev) => (prev + 1) % visibleAlerts.length);
    }
  };

  const handleSerialToggle = async () => {
    if (serialStatus === 'connecting') {
      return;
    }
    if (!serialBridgeRef.current) {
      serialBridgeRef.current = new S32K144SerialBridge();
    }

    const callbacks = {
      onTelemetryPatch: applyPatch,
      onStatusChange: (status: SerialStatus, message?: string) => {
        setSerialStatus(status);
        if (message) setSerialMessage(message);
      },
    };

    if (serialStatus === 'connected') {
      await serialBridgeRef.current.disconnect(callbacks);
    } else {
      setAutoDrive(false);
      await serialBridgeRef.current.connect(callbacks);
    }
  };

  return (
    <main className="hmi-shell">
      {/* Top Minimal Meta Strip */}
      <div className="hmi-meta-bar">
        <div className="hmi-meta-title">
          <span
            className={`hmi-status-dot ${
              serialStatus === 'connected'
                ? 'connected'
                : serialStatus === 'error'
                  ? 'error'
                  : ''
            }`}
          />
          <span>HMI Automotive Cluster</span>
          <span style={{ fontWeight: 400, color: 'var(--secondary-readout)', fontSize: '0.82rem' }}>
            {serialMessage}
          </span>
        </div>

        <div className="hmi-meta-actions">
          <button
            type="button"
            className={`meta-btn ${autoDrive ? 'active' : ''}`}
            onClick={() => setAutoDrive((prev) => !prev)}
          >
            {autoDrive ? 'Dừng chạy thử' : 'Chạy thử tự động'}
          </button>

          <button
            type="button"
            className={`meta-btn ${serialStatus === 'connected' ? 'active' : ''}`}
            disabled={serialStatus === 'connecting'}
            onClick={() => void handleSerialToggle()}
          >
            {serialStatus === 'connected'
              ? 'Ngắt UART S32K144'
              : serialStatus === 'connecting'
                ? 'Đang kết nối...'
                : 'Kết nối S32K144 UART'}
          </button>
        </div>
      </div>

      {/* Main Seamless Instrument Cluster Bezel */}
      <div className="cluster-bezel">
        <TelltaleBar telemetry={telemetry} blinkOn={blinkOn} />

        <AlertBanner
          visibleAlerts={visibleAlerts}
          acknowledgedCount={acknowledgedCount}
          activeAlertIndex={activeAlertIndex}
          onAcknowledgeAlert={handleAcknowledgeAlert}
          onCycleAlert={handleCycleAlert}
          onRestoreAcknowledged={() => setAcknowledgedIds([])}
        />

        <div className="cluster-grid">
          <PowertrainZone telemetry={telemetry} />

          <DriveTPMSZone
            telemetry={telemetry}
            pressureUnit={pressureUnit}
            onChangeUnit={setPressureUnit}
          />
        </div>
      </div>

      {/* Collapsible Signal Simulator Drawer */}
      <SimulatorDrawer
        open={simOpen}
        onToggleOpen={() => setSimOpen((prev) => !prev)}
        telemetry={telemetry}
        onPatch={(patch) => {
          setAutoDrive(false);
          applyPatch(patch);
        }}
        onToggleDoor={handleToggleDoor}
        onSetTirePressure={handleSetTirePressure}
      />
    </main>
  );
};
