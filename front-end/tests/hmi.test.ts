import test from 'node:test';
import assert from 'node:assert/strict';

import { DEFAULT_TELEMETRY, applyTelemetryPatch } from '../src/types/telemetry.ts';
import { evaluateAlerts } from '../src/engine/alertEngine.ts';
import { SCENARIO_PRESETS, resolvePresetTelemetry } from '../src/engine/presets.ts';
import {
  appendSerialChunk,
  MAX_SERIAL_BUFFER_CHARS,
  parseSerialLine,
  S32K144SerialBridge,
} from '../src/services/serialBridge.ts';

test('Audit #5a: evaluateAlerts shows (FL) in door title when master door_alert is true', () => {
  const state = applyTelemetryPatch(DEFAULT_TELEMETRY, {
    door_alert: true,
    gear_position: 'D',
    parking_brake: false,
  });
  const alerts = evaluateAlerts(state);
  const doorCrit = alerts.find((a) => a.id === 'door_open_driving_crit');
  assert.ok(doorCrit, 'expected door_open_driving_crit');
  assert.equal(doorCrit.title, 'Cửa xe đang mở (FL)');
});

test('Audit #5b: applyTelemetryPatch clears per-door flags when UART sends door_alert=false', () => {
  const withOpenFr = applyTelemetryPatch(DEFAULT_TELEMETRY, {
    doors: { fl: false, fr: true, rl: false, rr: false },
  });
  assert.equal(withOpenFr.door_alert, true);

  const clearedByUart = applyTelemetryPatch(withOpenFr, { door_alert: false });
  assert.equal(clearedByUart.door_alert, false);
  assert.deepEqual(clearedByUart.doors, { fl: false, fr: false, rl: false, rr: false });
  assert.equal(evaluateAlerts(clearedByUart).length, 0);
});

test('Audit #4: switching presets resets previous preset faults cleanly', () => {
  const overheatPreset = SCENARIO_PRESETS.find((p) => p.id === 'engine_overheat');
  const flatTirePreset = SCENARIO_PRESETS.find((p) => p.id === 'flat_tire_rl');
  const epbPreset = SCENARIO_PRESETS.find((p) => p.id === 'epb_fault');
  assert.ok(overheatPreset && flatTirePreset && epbPreset);

  let state = resolvePresetTelemetry(overheatPreset);
  assert.equal(state.hazard_light, true);
  assert.equal(state.coolant_temp_sim, 121);

  state = resolvePresetTelemetry(flatTirePreset);
  assert.equal(state.hazard_light, false, 'hazard_light from engine_overheat must not leak');
  assert.equal(state.tpms.rl, 21);

  state = resolvePresetTelemetry(epbPreset);
  assert.equal(state.tpms.rl, 32, 'flat tire from flat_tire_rl must not leak');
  assert.equal(state.parking_brake, true);
});

test('Audit #6: appendSerialChunk caps runaway non-newline noise at 4096 chars and recovers', () => {
  const noisy = appendSerialChunk('', 'X'.repeat(5000));
  assert.equal(noisy.lines.length, 0);
  assert.ok(noisy.nextBuffer.length <= MAX_SERIAL_BUFFER_CHARS);

  const valid = appendSerialChunk(noisy.nextBuffer, '{"speed_sim":88,"coolant_temp_sim":140}\n');
  assert.equal(valid.lines.length, 1);
  assert.equal(valid.nextBuffer, '');

  const parsed = parseSerialLine(valid.lines[0]);
  assert.deepEqual(parsed, { speed_sim: 88, coolant_temp_sim: 130 });
});

test('All 7 P1 critical thresholds match S32K144 firmware and Qt TelemetryStore', () => {
  const base = { ...DEFAULT_TELEMETRY, parking_brake: false, gear_position: 'D' as const };
  assert.equal(evaluateAlerts({ ...base, coolant_temp_sim: 114 }).some((a) => a.id === 'engine_overheat_crit'), false);
  assert.equal(evaluateAlerts({ ...base, coolant_temp_sim: 115 }).some((a) => a.id === 'engine_overheat_crit'), true);

  assert.equal(evaluateAlerts({ ...base, parking_brake: true, speed_sim: 0 }).some((a) => a.id === 'epb_driving_crit'), false);
  assert.equal(evaluateAlerts({ ...base, parking_brake: true, speed_sim: 1 }).some((a) => a.id === 'epb_driving_crit'), true);

  assert.equal(evaluateAlerts({ ...base, fuel_sim: 8 }).some((a) => a.id === 'fuel_crit'), false);
  assert.equal(evaluateAlerts({ ...base, fuel_sim: 7 }).some((a) => a.id === 'fuel_crit'), true);

  assert.equal(evaluateAlerts({ ...base, seat_belt_alert: true, speed_sim: 14.9 }).some((a) => a.id === 'seatbelt_crit'), false);
  assert.equal(evaluateAlerts({ ...base, seat_belt_alert: true, speed_sim: 15 }).some((a) => a.id === 'seatbelt_crit'), true);

  assert.equal(evaluateAlerts({ ...base, batteries: 11.5 }).some((a) => a.id === 'battery_crit'), false);
  assert.equal(evaluateAlerts({ ...base, batteries: 11.4 }).some((a) => a.id === 'battery_crit'), true);
});

test('Finding #2: S32K144SerialBridge cleans up port after mid-stream error so reconnect works', async () => {
  let openCalls = 0;
  let shouldThrowOnRead = true;
  const origNav = globalThis.navigator;

  const makeMockPort = () => {
    let closed = false;
    return {
      async open() {
        openCalls++;
      },
      async close() {
        closed = true;
      },
      readable: new ReadableStream<Uint8Array>({
        pull(controller) {
          if (shouldThrowOnRead) {
            controller.error(new Error('Device unplugged'));
          } else if (!closed) {
            controller.enqueue(new TextEncoder().encode('{"speed_sim":42}\n'));
            controller.close();
          }
        },
      }),
    };
  };

  Object.defineProperty(globalThis, 'navigator', {
    configurable: true,
    value: {
      serial: {
        async requestPort() {
          return makeMockPort();
        },
      },
    },
  });

  try {
    const bridge = new S32K144SerialBridge();
    const statuses: string[] = [];
    const patches: Array<Record<string, unknown>> = [];
    const cb = {
      onTelemetryPatch: (p: Record<string, unknown>) => patches.push(p),
      onStatusChange: (s: string) => statuses.push(s),
    };

    await bridge.connect(cb);
    await new Promise((r) => setTimeout(r, 25));
    assert.ok(statuses.includes('error'), 'first connection should report mid-stream error');

    // Reconnect after replugging USB must NOT be blocked by stale this.port
    shouldThrowOnRead = false;
    await bridge.connect(cb);
    await new Promise((r) => setTimeout(r, 25));
    assert.equal(openCalls, 2, 'second connect() must open the new port');
    assert.equal(patches.length, 1);
    assert.equal(patches[0].speed_sim, 42);
  } finally {
    Object.defineProperty(globalThis, 'navigator', {
      configurable: true,
      value: origNav,
    });
  }
});
