// Existing credentials are read from stdin and are never rotated or disabled.
import {
  Client as ModernClient,
  StreamableHTTPClientTransport as ModernTransport,
} from '@modelcontextprotocol/client';
import { setTimeout as wait } from 'node:timers/promises';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { Client } from '@modelcontextprotocol/sdk/client/index.js';
import { StreamableHTTPClientTransport } from '@modelcontextprotocol/sdk/client/streamableHttp.js';

const [host, flag, option, extra] = process.argv.slice(2);
const offlineScale = option === '--expect-offline-scale';
if (
  !host ||
  flag !== '--existing' ||
  !/^[a-z0-9.-]+$/i.test(host) ||
  (option !== undefined && !offlineScale) ||
  extra !== undefined
) {
  throw new Error('Usage: node check-hardware.mjs HOST --existing [--expect-offline-scale]');
}
const origin = `http://${host}`;
const url = new URL('/mcp', origin);
let token;
const response = await fetch(`${origin}/api/mcp`, {
  redirect: 'error',
  signal: AbortSignal.timeout(6000),
});
assert.ok(response.ok, 'Cannot read MCP configuration');
const state = await response.json();
assert.ok(state.enabled && !state.writes, 'Enable MCP in read-only mode first');

function checkProfileResult(name, data, inputs) {
  if (name === 'get_profile' && offlineScale) inputs.validate_profile = { profile: data };
  if (name === 'validate_profile') {
    assert.equal(data.valid, true);
    if (offlineScale) assert.match(data.warning, /weight control unavailable/i);
    else assert.equal(data.warning, undefined);
  }
}

function checkWater(water) {
  assert.ok(['none', 'switch', 'tof'].includes(water.sensor));
  assert.equal(typeof water.available, 'boolean');
  assert.equal(typeof water.low, water.available ? 'boolean' : 'undefined');
  if (water.sensor === 'tof' && water.available) assert.ok(water.percent >= 0 && water.percent <= 100);
  else assert.equal(water.percent, undefined);
}

function checkScale(data) {
  assert.ok(['hardware', 'bluetooth', 'inactive', 'estimation'].includes(data.source));
  assert.equal(data.available, Number.isFinite(data.weightG));
  assert.equal(typeof data.bluetooth.connected, 'boolean');
  if (!data.bluetooth.connected) assert.equal(data.bluetooth.batteryPercent, undefined);
  for (const cell of ['cell1', 'cell2']) {
    assert.equal(data.hardware[cell + 'Valid'], Number.isFinite(data.hardware[cell + 'G']));
  }
}

function checkMaintenance(data) {
  for (const schedule of [data.backflush, data.descaling]) {
    assert.equal(typeof schedule.due, 'boolean');
    assert.ok(schedule.sinceEpochSec >= 0 && schedule.shotsSince >= 0 && schedule.intervalShots >= 0);
  }
  assert.ok(data.backflush.intervalDays >= 0 && data.descaling.intervalWeeks >= 0);
}

function checkDiagnostics(data) {
  assert.ok(data.uptimeMs > 0 && data.freeHeapBytes > 0);
  assert.ok(Array.isArray(data.warnings));
  for (const warning of data.warnings) {
    assert.ok(warning.key && warning.label);
    assert.ok(['warning', 'error'].includes(warning.severity));
  }
}

function checkShotResult(name, data, inputs) {
  if (name === 'list_shots') inputs.get_shot.id = data.shots[0].id;
  if (name === 'get_shot') {
    assert.equal(data.id, inputs.get_shot.id);
    assert.ok(Array.isArray(data.phases) && data.activeSamples > 0);
    assert.ok(data.points.length > 0 && data.points.length <= 40);
  }
}

function checkResult(name, result, inputs) {
  const data = result.structuredContent;
  if (result.isError) throw new Error(`${name}: ${result.content[0]?.text ?? 'tool failed'}`);
  assert.ok(data && Object.keys(data).length, `${name}: no usable result`);
  assert.deepEqual(JSON.parse(result.content[0].text), data);
  if (name === 'get_machine_status') {
    assert.equal(data.busy, false);
    checkWater(data.water);
    const { addons, gearpumpAddon } = data.capabilities;
    assert.ok(Array.isArray(addons) && addons.every(Number.isInteger));
    assert.equal(gearpumpAddon, addons.includes(7));
  }
  if (name === 'get_scale_status') checkScale(data);
  if (name === 'get_maintenance_status') checkMaintenance(data);
  if (name === 'get_settings') assert.ok(Number.isFinite(data.temperatureOffsetC) && data.scale);
  if (name === 'get_diagnostics') checkDiagnostics(data);
  if (name === 'list_profiles') {
    assert.ok(data.profiles.length > 0);
    for (const key of ['id', 'label', 'type', 'selected', 'favorite']) assert.ok(key in data.profiles[0]);
  }
  checkShotResult(name, data, inputs);
  checkProfileResult(name, data, inputs);
  console.log(name, 'OK', data.shots?.length ?? data.profiles?.length ?? '');
}

async function check(client, Transport, modern) {
  try {
    const expected = [
      'get_machine_status',
      'get_settings',
      'get_diagnostics',
      'get_maintenance_status',
      'get_scale_status',
      'list_profiles',
      'get_profile',
      'validate_profile',
      'list_shots',
      'get_shot',
    ];
    await client.connect(
      new Transport(url, {
        requestInit: { redirect: 'error', headers: { Authorization: `Bearer ${token}` } },
      }),
      { timeout: 5000 },
    );
    const server = client.getServerVersion();
    assert.equal(server.name, 'gaggimate-display');
    console.log(server.name, server.version, modern ? 'modern SDK' : 'legacy SDK');
    if (modern) assert.equal(client.getNegotiatedProtocolVersion(), '2026-07-28');
    const { tools } = await client.listTools({}, { timeout: 5000 });
    assert.equal(tools.length, expected.length);
    assert.deepEqual(new Set(tools.map(t => t.name)), new Set(expected));
    assert.ok(tools.every(t => t.annotations?.readOnlyHint === true));
    // Use a time-only draft: the active profile may be a maintenance program or need an offline scale.
    const inputs = {
      list_shots: { includeNotes: true },
      get_shot: { includeCurve: true },
      validate_profile: {
        profile: {
          label: 'MCP check',
          type: 'standard',
          description: 'Not saved',
          temperature: 93,
          phases: [{ name: 'Brew', phase: 'brew', valve: 1, pump: 100, duration: 25 }],
        },
      },
    };
    for (const name of expected) {
      await wait(140);
      const request = { name, arguments: inputs[name] ?? {} };
      const options = { timeout: 6000 };
      const result = modern
        ? await client.callTool(request, options)
        : await client.callTool(request, undefined, options);
      checkResult(name, result, inputs);
    }
  } finally {
    await client.close();
  }
}
try {
  token = readFileSync(0, 'utf8').trim();
  if (!/^[a-f0-9]{64}$/.test(token)) throw new Error('Invalid token');
  const unauthorized = await fetch(url, {
    method: 'POST',
    redirect: 'error',
    signal: AbortSignal.timeout(5000),
  });
  assert.equal(unauthorized.status, 401);
  console.log('Unauthenticated request: 401');
  await check(
    new Client({ name: 'hardware-check', version: '1' }),
    StreamableHTTPClientTransport,
    false,
  );
  const modern = new ModernClient({ name: 'hardware-check', version: '2' });
  modern.setVersionNegotiation({ mode: { pin: '2026-07-28' } });
  await check(modern, ModernTransport, true);
} catch (error) {
  console.error(error.message.replaceAll(token, '[hidden]').slice(0, 160));
  process.exitCode = 1;
}
