import type { GearPosition, VehicleTelemetry } from '../types/telemetry';

export type SerialStatus = 'disconnected' | 'connecting' | 'connected' | 'unsupported' | 'error';

export const MAX_SERIAL_BUFFER_CHARS = 4096;

export interface SerialBridgeCallbacks {
  onTelemetryPatch: (patch: Partial<VehicleTelemetry>) => void;
  onStatusChange: (status: SerialStatus, message?: string) => void;
}

interface SerialPortLike {
  open(options: { baudRate: number }): Promise<void>;
  close(): Promise<void>;
  readable: ReadableStream<Uint8Array> | null;
}

interface NavigatorWithSerial extends Navigator {
  serial?: {
    requestPort(): Promise<SerialPortLike>;
  };
}

const VALID_GEARS = new Set<GearPosition>(['P', 'R', 'N', 'D']);

export function appendSerialChunk(
  currentBuffer: string,
  chunk: string,
): { lines: string[]; nextBuffer: string } {
  const combined = currentBuffer + chunk;
  if (!combined.includes('\n')) {
    return {
      lines: [],
      nextBuffer: combined.length > MAX_SERIAL_BUFFER_CHARS ? '' : combined,
    };
  }

  const parts = combined.split(/\r?\n/);
  const tail = parts.pop() ?? '';
  const validLines = parts.filter((line) => line.length > 0 && line.length <= MAX_SERIAL_BUFFER_CHARS);
  return {
    lines: validLines,
    nextBuffer: tail.length > MAX_SERIAL_BUFFER_CHARS ? '' : tail,
  };
}

/**
 * Parses line-delimited JSON packets from S32K144 UART.
 */
export function parseSerialLine(rawLine: string): Partial<VehicleTelemetry> | null {
  const trimmed = rawLine.trim();
  if (!trimmed || !trimmed.startsWith('{')) return null;

  try {
    const data = JSON.parse(trimmed) as Record<string, unknown>;
    const patch: Partial<VehicleTelemetry> = {};

    if (typeof data.turn_left === 'boolean') patch.turn_left = data.turn_left;
    if (typeof data.turn_right === 'boolean') patch.turn_right = data.turn_right;
    if (typeof data.hazard_light === 'boolean') patch.hazard_light = data.hazard_light;
    if (typeof data.hazzard_light === 'boolean') patch.hazard_light = data.hazzard_light;
    if (typeof data.speed_sim === 'number') patch.speed_sim = clamp(data.speed_sim, 0, 240);
    if (typeof data.rpm_sim === 'number') patch.rpm_sim = clamp(data.rpm_sim, 0, 8000);
    if (typeof data.fuel_sim === 'number') patch.fuel_sim = clamp(data.fuel_sim, 0, 100);
    if (typeof data.coolant_temp_sim === 'number') {
      patch.coolant_temp_sim = clamp(data.coolant_temp_sim, 50, 130);
    }
    if (typeof data.batteries === 'number') patch.batteries = clamp(data.batteries, 10, 15.5);
    if (typeof data.door_alert === 'boolean') patch.door_alert = data.door_alert;
    if (typeof data.seat_belt_alert === 'boolean') patch.seat_belt_alert = data.seat_belt_alert;
    if (typeof data.parking_brake === 'boolean') patch.parking_brake = data.parking_brake;

    if (typeof data.gear_position === 'string' && VALID_GEARS.has(data.gear_position as GearPosition)) {
      patch.gear_position = data.gear_position as GearPosition;
    }

    if (data.tpms && typeof data.tpms === 'object') {
      const tpmsObj = data.tpms as Record<string, unknown>;
      if (
        typeof tpmsObj.fl === 'number' &&
        typeof tpmsObj.fr === 'number' &&
        typeof tpmsObj.rl === 'number' &&
        typeof tpmsObj.rr === 'number'
      ) {
        patch.tpms = {
          fl: clamp(tpmsObj.fl, 0, 50),
          fr: clamp(tpmsObj.fr, 0, 50),
          rl: clamp(tpmsObj.rl, 0, 50),
          rr: clamp(tpmsObj.rr, 0, 50),
        };
      }
    }

    return Object.keys(patch).length > 0 ? patch : null;
  } catch {
    return null;
  }
}

function clamp(val: number, min: number, max: number): number {
  return Math.min(max, Math.max(min, val));
}

export class S32K144SerialBridge {
  private port: SerialPortLike | null = null;
  private reader: ReadableStreamDefaultReader<Uint8Array> | null = null;
  private keepReading = false;
  private connecting = false;

  async connect(callbacks: SerialBridgeCallbacks, baudRate = 115200): Promise<void> {
    if (this.port || this.connecting) return;

    const nav = navigator as NavigatorWithSerial;
    if (!nav.serial) {
      callbacks.onStatusChange(
        'unsupported',
        'Trình duyệt không hỗ trợ Web Serial (dùng Chrome/Edge).',
      );
      return;
    }

    this.connecting = true;
    try {
      callbacks.onStatusChange('connecting', 'Đang chọn cổng UART S32K144...');
      const port = await nav.serial.requestPort();
      await port.open({ baudRate });
      this.port = port;
      this.keepReading = true;
      callbacks.onStatusChange('connected', `Đã kết nối UART @ ${baudRate} bps`);
      void this.readLoop(callbacks);
    } catch (err) {
      const message = err instanceof Error ? err.message : 'Không thể mở cổng Serial';
      callbacks.onStatusChange('error', message);
    } finally {
      this.connecting = false;
    }
  }

  private async readLoop(callbacks: SerialBridgeCallbacks): Promise<void> {
    if (!this.port?.readable) return;

    const decoder = new TextDecoder();
    let buffer = '';
    let errored = false;

    try {
      this.reader = this.port.readable.getReader();
      while (this.keepReading) {
        const { value, done } = await this.reader.read();
        if (done) break;
        if (value) {
          const chunk = decoder.decode(value, { stream: true });
          const { lines, nextBuffer } = appendSerialChunk(buffer, chunk);
          buffer = nextBuffer;
          for (const line of lines) {
            const patch = parseSerialLine(line);
            if (patch) callbacks.onTelemetryPatch(patch);
          }
        }
      }
    } catch (err) {
      errored = true;
      if (this.keepReading) {
        const message = err instanceof Error ? err.message : 'Mất kết nối Serial';
        callbacks.onStatusChange('error', message);
      }
    } finally {
      this.reader?.releaseLock();
      this.reader = null;
      if (this.keepReading) {
        this.keepReading = false;
        const stalePort = this.port;
        this.port = null;
        if (stalePort) {
          try {
            await stalePort.close();
          } catch {
            // Port may already be closed after hardware unplug
          }
        }
        if (!errored) {
          callbacks.onStatusChange('disconnected', 'Đã ngắt kết nối Serial');
        }
      }
    }
  }

  async disconnect(callbacks: SerialBridgeCallbacks): Promise<void> {
    this.keepReading = false;
    try {
      if (this.reader) {
        await this.reader.cancel();
        this.reader.releaseLock();
        this.reader = null;
      }
      if (this.port) {
        await this.port.close();
        this.port = null;
      }
    } finally {
      callbacks.onStatusChange('disconnected', 'Đã ngắt kết nối Serial');
    }
  }
}
