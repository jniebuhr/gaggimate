// @ts-check
import { createContext } from 'preact';
import { parseWarningStates } from '../utils/warnings.js';
import { signal } from '@preact/signals';
import uuidv4 from '../utils/uuid.js';
import { isApp } from '../app/platform.js';
import { machineSocketUrl } from '../app/machines.js';

/** @typedef {import('./machineTypes.js').MachineState} MachineState */
/** @typedef {import('./machineTypes.js').MachineStatus} MachineStatus */
/** @typedef {import('./machineTypes.js').Capabilities} Capabilities */
/** @typedef {import('./machineTypes.js').ScaleState} ScaleState */
/** @typedef {import('./machineTypes.js').StatusFrame} StatusFrame */
/** @typedef {import('./machineTypes.js').SocketMessage} SocketMessage */
/** @typedef {(message: SocketMessage) => void} SocketListener */

function randomId() {
  return Math.random()
    .toString(36)
    .replace(/[^a-z]+/g, '')
    .substr(2, 10);
}

export default class ApiService {
  /** @type {WebSocket | null} */
  socket = null;
  /** @type {Record<string, Record<string, SocketListener>>} */
  listeners = {};
  reconnectAttempts = 0;
  maxReconnectDelay = 30000; // Maximum delay of 30 seconds
  baseReconnectDelay = 1000; // Start with 1 second delay
  /** @type {ReturnType<typeof setTimeout> | undefined} */
  reconnectTimeout = undefined;

  // socketUrl/state let extra instances watch other machines without touching the dashboard's state.
  /**
   * @param {object} [options]
   * @param {string | null} [options.socketUrl]
   * @param {import('@preact/signals').Signal<MachineState>} [options.state]
   */
  constructor({ socketUrl = null, state = machine } = {}) {
    this.socketUrl = socketUrl;
    this.state = state;
    this.closed = false;
  }

  // Disconnects without scheduling reconnects until reopen().
  close() {
    this.closed = true;
    clearTimeout(this.reconnectTimeout);
    this._dropSocket();
    this._markDisconnected();
  }

  reopen() {
    this.closed = false;
    this.reconnectAttempts = 0;
    this.connect();
  }

  async connect() {
    clearTimeout(this.reconnectTimeout);
    this.reconnectTimeout = undefined;
    try {
      this._dropSocket();

      const wsProtocol = window.location.protocol === 'https:' ? 'wss://' : 'ws://';
      const socketUrl =
        this.socketUrl ?? (isApp ? machineSocketUrl() : `${wsProtocol}${window.location.host}/ws`);
      // In the app there's nothing to connect to until a machine has been set up.
      if (!socketUrl) return;
      const socket = new WebSocket(socketUrl);
      this.socket = socket;

      // Late events from a replaced socket (e.g. a close queued while iOS suspended the app) must not touch state.
      const current = handler => event => socket === this.socket && handler.call(this, event);
      socket.addEventListener('message', current(this._onMessage));
      socket.addEventListener('close', current(this._onClose));
      socket.addEventListener('error', current(this._onError));
      socket.addEventListener('open', current(this._onOpen));
    } catch (error) {
      console.error('WebSocket connection error:', error);
      this._scheduleReconnect();
    }
  }

  // Detaches before closing so the old socket's close event counts as stale.
  _dropSocket() {
    const socket = this.socket;
    this.socket = null;
    socket?.close();
  }

  _onOpen() {
    console.log('WebSocket connected successfully');
    this.reconnectAttempts = 0;
    this.state.value = {
      ...this.state.value,
      connected: true,
    };
  }

  _onClose() {
    console.log('WebSocket connection closed');
    this._markDisconnected();
    this._scheduleReconnect();
  }

  _markDisconnected() {
    this.state.value = {
      ...this.state.value,
      connected: false,
      // scan:complete can't arrive on a dead socket, so don't leave the spinner latched.
      scale: { ...this.state.value.scale, scanning: false },
    };
  }

  /** @param {Event} error */
  _onError(error) {
    console.error('WebSocket error:', error);
    if (this.socket) {
      this.socket.close();
    }
  }

  _scheduleReconnect() {
    if (this.closed) return;
    if (this.reconnectTimeout) {
      clearTimeout(this.reconnectTimeout);
    }

    // Calculate delay with exponential backoff
    const delay = Math.min(
      this.baseReconnectDelay * Math.pow(2, this.reconnectAttempts),
      this.maxReconnectDelay,
    );

    console.log(`Scheduling reconnect attempt ${this.reconnectAttempts + 1} in ${delay}ms`);

    this.reconnectTimeout = setTimeout(() => {
      this.reconnectAttempts++;
      this.connect();
    }, delay);
  }

  /** @param {MessageEvent<string>} event */
  _onMessage(event) {
    /** @type {SocketMessage} */
    let message;
    try {
      message = JSON.parse(event.data);
    } catch {
      return; // Discard malformed messages to avoid crashing the WS handler.
    }
    const listeners = Object.values(this.listeners[message.tp] || {});
    if (message.tp === 'evt:status') {
      this._onStatus(/** @type {StatusFrame} */ (message));
    } else if (message.tp === 'evt:hardware-scale') {
      this._onHardwareScale(message);
    } else if (message.tp.startsWith('evt:scale:')) {
      this._onScaleEvent(message);
    }
    for (const listener of listeners) {
      listener(message);
    }
  }

  /** @param {SocketMessage} event */
  send(event) {
    if (this.socket && this.socket.readyState === WebSocket.OPEN) {
      this.socket.send(JSON.stringify(event));
    } else {
      throw new Error('WebSocket is not connected');
    }
  }

  /**
   * Sends a `req:<name>` message and resolves with the `res:<name>` answer carrying the same `rid`.
   * @param {SocketMessage} data
   * @returns {Promise<SocketMessage>}
   */
  async request(data) {
    if (!this.socket || this.socket.readyState !== WebSocket.OPEN) {
      throw new Error('WebSocket is not connected');
    }

    const returnType = `res:${data.tp.substring(4)}`;
    const rid = uuidv4();
    const message = { ...data, rid };
    return new Promise((resolve, reject) => {
      let timeoutId;

      // Create a listener for the response with matching rid
      const listenerId = this.on(returnType, response => {
        if (response.rid === rid) {
          // Clean up the listener and cancel the timeout to free the closure.
          clearTimeout(timeoutId);
          this.off(returnType, listenerId);
          resolve(response);
        }
      });

      // Send the request
      this.send(message);

      // Timeout: reject if no matching response arrives within 30 seconds
      timeoutId = setTimeout(() => {
        this.off(returnType, listenerId);
        reject(new Error(`Request ${data.tp} timed out`));
      }, 30000); // 30 second timeout
    });
  }

  /**
   * @param {string} type Message `tp` to listen for.
   * @param {SocketListener} listener
   * @returns {string} Listener id for off().
   */
  on(type, listener) {
    const id = randomId();
    if (!this.listeners[type]) {
      this.listeners[type] = {};
    }
    this.listeners[type][id] = listener;
    return id;
  }

  /**
   * @param {string} type
   * @param {string} id
   */
  off(type, id) {
    delete this.listeners[type][id];
  }

  // evt:status frames are partial: fast telemetry every tick, slow state only when it changes
  // (plus a full snapshot on connect and every 10 s). Merge onto the last known status.
  /** @param {StatusFrame} message */
  _onStatus(message) {
    /** @param {keyof StatusFrame} key */
    const has = key => Object.prototype.hasOwnProperty.call(message, key);
    const status = { ...this.state.value.status };
    /**
     * @param {keyof StatusFrame} key
     * @param {keyof MachineStatus} name
     * @param {(value: any) => any} [convert]
     */
    const map = (key, name, convert = v => v) => {
      // Keys vary per call, so write through an index type; the key params keep the names checked.
      if (has(key)) /** @type {Record<string, unknown>} */ (status)[name] = convert(message[key]);
    };
    map('du', 'displayUptime');
    map('dip', 'displayIPAddress');
    map('dap', 'displayAPAddress');
    map('ct', 'currentTemperature');
    map('tt', 'targetTemperature');
    map('cst', 'currentSteamTemperature');
    map('tst', 'targetSteamTemperature');
    map('sa', 'steamActive');
    map('sca', 'steamControlsAvailable');
    map('pr', 'currentPressure');
    map('pt', 'targetPressure');
    map('tw', 'targetWeight', v => v || 0);
    map('fl', 'currentFlow');
    map('awl', 'albaWaterLevelAvailable');
    map('htl', 'hasTankLevel');
    map('tlo', 'tankLevelOK', v => v ?? null);
    map('hsl', 'hasSteamLevel');
    map('sbl', 'steamBoilerLow', v => v ?? null);
    map('tf', 'targetFlow', v => v || 0);
    map('m', 'mode');
    map('p', 'selectedProfile');
    map('puid', 'selectedProfileId');
    map('bt', 'brewTarget', v => !!v);
    map('btd', 'brewTargetDuration', v => v || 0);
    map('bta', 'volumetricAvailable', v => v || false);
    map('gtd', 'grindTargetDuration', v => v || 0);
    map('gtv', 'grindTargetVolume', v => v || 0);
    map('gt', 'grindTarget', v => v || 0);
    map('gact', 'grindActive', v => v || false);
    map('cw', 'currentWeight', v => v || 0);
    map('smartDose', 'smartDose');
    map('bc', 'bluetoothConnected', v => v || false);
    map('scaleSource', 'activeScaleSource', v => v || 'inactive');
    map('sbat', 'scaleBattery', v => v ?? null);
    map('process', 'process', v => v || null);
    map('rssi', 'rssi', v => v || 0);
    map('lnk', 'controllerLink', v => v || 'none');
    map('lat', 'lat', v => v || 0);
    map('rtx', 'rtx', v => v || 0);
    map('tof', 'tofDistance', v => v || 0);
    map('pw', 'currentPumpPower', v => v ?? 0);
    map('hp', 'currentBoilerPower', v => v ?? 0);
    map('pkr', 'currentPuckResistance', v => v ?? 0);
    map('pf', 'currentPuckFlow', v => v ?? 0);
    // @ts-expect-error The firmware never sends `cv` (WebSocketHandler::publishTelemetry), so this stays 0.
    map('cv', 'currentCoffeeVolume', v => v ?? 0);
    map('up', 'update', v => !!v);
    map('warn', 'warnings', parseWarningStates);
    map('sys', 'system', v => ({ state: v?.s ?? 'ready', message: v?.m ?? '', code: v?.c ?? 0 }));
    status.activeTargetWeight = (status.process?.a && status.targetWeight) || 0;
    status.timestamp = new Date();

    const capabilities = { ...this.state.value.capabilities };
    if (has('cd')) capabilities.dimming = message.cd;
    if (has('cp')) capabilities.pressure = message.cp;
    if (has('led')) capabilities.ledControl = message.led;
    if (has('tofc')) capabilities.tof = message.tofc;
    if (has('gp')) capabilities.gearpumpAddon = !!message.gp;
    if (has('db')) capabilities.dualBoiler = message.db;
    if (has('hs')) capabilities.hardwareScale = !!message.hs;
    if (has('sd')) capabilities.sdCard = !!message.sd;
    if (has('hl')) capabilities.headless = !!message.hl;

    // Only telemetry frames extend the chart history; state-only frames would duplicate points.
    let history = this.state.value.history;
    if (has('ct')) {
      const historyEntry = { ...status };
      delete historyEntry.process;
      delete historyEntry.warnings;
      history = [...history, historyEntry].slice(-600);
    }

    this.state.value = { ...this.state.value, connected: true, status, capabilities, history };
  }

  /** @param {SocketMessage} message */
  _onScaleEvent(message) {
    const now = Date.now();
    switch (message.tp) {
      case 'evt:scale:scan:complete':
        updateScaleState({ scanning: false });
        break;
      case 'evt:scale:connect:error':
        updateScaleState({
          connectError: { address: message.address, reason: message.reason, at: now },
        });
        break;
      case 'evt:scale:connect:success':
        updateScaleState({ connectError: null, disconnected: null });
        break;
      case 'evt:scale:disconnect':
        updateScaleState({
          disconnected: { address: message.address, name: message.name, at: now },
        });
        break;
    }
  }

  /** @param {SocketMessage} message */
  _onHardwareScale(message) {
    this.state.value = {
      ...this.state.value,
      status: {
        ...this.state.value.status,
        hardwareScaleCell1Weight: message.c1 ?? 0,
        hardwareScaleCell2Weight: message.c2 ?? 0,
        hardwareScaleCell1Valid: !!message.c1v,
        hardwareScaleCell2Valid: !!message.c2v,
      },
    };
  }
}

export const ApiServiceContext = createContext(/** @type {ApiService | null} */ (null));

// Fresh per-machine state; `machine` is the one the UI renders.
export const createMachineState = () => {
  /** @type {MachineState} */
  const initial = {
    connected: false,
    status: {
      currentTemperature: 0,
      targetTemperature: 0,
      currentSteamTemperature: 0,
      targetSteamTemperature: 0,
      currentFlow: 0,
      targetFlow: 0,
      mode: 0,
      selectedProfile: '',
      selectedProfileId: null,
      brewTargetDuration: 0,
      grindTargetDuration: 0,
      grindTargetVolume: 0,
      grindTarget: 0,
      grindActive: false,
      process: null,
      update: false,
      warnings: [],
      system: null,
    },
    capabilities: {
      pressure: false,
      dimming: false,
      dualBoiler: false,
      hardwareScale: false,
      sdCard: false,
      headless: false,
    },
    // BLE scale lifecycle from evt:scale:* (GM-257).
    scale: {
      scanning: false,
      connectError: null,
      disconnected: null,
    },
    history: [],
  };
  return signal(initial);
};

export const machine = createMachineState();

/** @param {Partial<ScaleState>} patch */
export const updateScaleState = patch => {
  machine.value = { ...machine.value, scale: { ...machine.value.scale, ...patch } };
};

let settingsCache = null;
let settingsData = null;

export const prefetchSettings = () => {
  if (!settingsCache) {
    settingsCache = fetch('/api/settings')
      .then(res => {
        if (!res.ok) {
          throw new Error(`HTTP error! status: ${res.status}`);
        }
        return res.json();
      })
      .then(data => {
        settingsData = data;
        return data;
      })
      .catch(err => {
        settingsCache = null;
        throw err;
      });
  }
  return settingsCache;
};

export const getCachedSettings = () => settingsData;

export const updateSettingsCache = data => {
  settingsData = data;
  settingsCache = Promise.resolve(data);
};

export const invalidateSettingsCache = () => {
  settingsData = null;
  settingsCache = null;
};
