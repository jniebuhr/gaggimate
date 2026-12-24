// Run with the compiled display_protocol.cpp harness. Only tool data is mocked.
import assert from "node:assert/strict";

import { execFileSync } from "node:child_process";
import { createServer } from "node:http";
import { Client } from "@modelcontextprotocol/sdk/client/index.js";
import { StreamableHTTPClientTransport } from "@modelcontextprotocol/sdk/client/streamableHttp.js";

import {
  Client as ModernClient,
  StreamableHTTPClientTransport as ModernTransport,
} from "@modelcontextprotocol/client";

const examples = {
  list_shots: { limit: 20, offset: 10, includeNotes: true },
  get_shot: { id: "latest", includeCurve: true, includeNotes: false },
  validate_profile: { profile: { label: "Example" } },
  create_profile: { profile: { label: "Example" } },
  update_profile: { id: "one", profile: { label: "New" } },
  select_profile: { id: "one" },
  set_profile_favorite: { id: "one", favorite: false },
  delete_profile: { id: "one", confirmId: "one" },
  delete_shot: { id: "1", confirmId: "1" },
  update_shot_notes: { id: "1", patch: { rating: 4 } },
};
const writes = [
  "create_profile",
  "update_profile",
  "select_profile",
  "set_profile_favorite",
  "delete_profile",
  "delete_shot",
  "update_shot_notes",
];
function dispatch(body, headers = {}) {
  const input = { body, ...headers };
  const line = execFileSync("./.pio/display-protocol", [], {
    cwd: new URL("../", import.meta.url),
    input: JSON.stringify(input) + "\n",
    encoding: "utf8",
  });
  return [Number(line.slice(0, 3)), JSON.parse(line.slice(4))];
}
const server = createServer(async (req, res) => {
  if (req.method !== "POST") return res.writeHead(405).end();
  let body = "";
  for await (const chunk of req) body += chunk;
  const [status, out] = dispatch(JSON.parse(body), {
    version: req.headers["mcp-protocol-version"],
    method: req.headers["mcp-method"],
    name: req.headers["mcp-name"],
  });
  if (status === 202) return res.writeHead(status).end();
  res
    .writeHead(status, { "Content-Type": "application/json" })
    .end(JSON.stringify(out));
});
await new Promise((resolve) => server.listen(0, "127.0.0.1", resolve));
const client = new Client({ name: "display-test", version: "1" });
try {
  await client.connect(
    new StreamableHTTPClientTransport(
      new URL(`http://127.0.0.1:${server.address().port}/mcp`),
    ),
  );
  await client.ping();
  const { tools } = await client.listTools();
  assert.deepEqual(tools.map(t => t.name), [
    "get_machine_status", "get_settings", "get_diagnostics",
    "get_maintenance_status", "get_scale_status", "list_profiles", "get_profile", "validate_profile", "list_shots", "get_shot",
  ]);
  for (const { name, annotations } of tools) {
    assert.equal(annotations.readOnlyHint, true);
    const result = await client.callTool({
      name,
      arguments: examples[name] ?? {},
    });
    assert.equal(result.structuredContent.called, name);
  }
  for (const [name, args] of [
    ["update_profile", {}],
    ["list_shots", { limit: 0 }],
    ["list_shots", { limit: 21 }],
    ["list_profiles", { offset: -1 }],
    ["get_profile", { id: 4 }],
    ["get_profile", { id: "foo\u0000bar" }],
    ["get_profile", { id: "a".repeat(65) }],
    ["get_machine_status", { write: true }],
    ["get_maintenance_status", { reset: true }],
    ["get_scale_status", { tare: true }],
    ["list_shots", { offset: -1 }],
    ["list_shots", { includeNotes: 1 }],
    ["get_shot", { includeCurve: "true" }],
    ["get_shot", { includeNotes: null }],
    ["get_shot", { rawOffset: -1 }],
    ["get_shot", { bean: "A" }],
  ]) {
    const [, out] = dispatch({
      jsonrpc: "2.0",
      id: 1,
      method: "tools/call",
      params: { name, arguments: args },
    });
    if (name === "update_profile") assert.equal(out.error.code, -32602);
    else assert.equal(out.result.isError, true);
  }
  assert.equal(
    dispatch({ jsonrpc: "2.0", method: "notifications/initialized" })[0],
    202,
  );
  const list = { jsonrpc: "2.0", id: 1, method: "tools/list" };
  const unlocked = dispatch(list, { writes: true })[1].result.tools;
  assert.equal(unlocked.length, 17);
  assert.deepEqual(
    unlocked.filter((t) => !t.annotations.readOnlyHint).map((t) => t.name),
    writes,
  );
  for (const name of writes) {
    const request = {
      ...list,
      method: "tools/call",
      params: { name, arguments: examples[name] },
    };
    assert.equal(dispatch(request)[1].error.code, -32602);
    assert.equal(
      dispatch(request, { writes: true })[1].result.structuredContent.called,
      name,
    );
    if (name.startsWith("delete_")) {
      assert.equal(unlocked.find(t => t.name === name).annotations.destructiveHint, true);
      request.params.arguments = { id: "one", confirmId: "other" };
      assert.equal(dispatch(request, { writes: true })[1].result.isError, true);
      request.params.arguments = { id: "one" };
      assert.equal(dispatch(request, { writes: true })[1].result.isError, true);
    }
    if (name === "set_profile_favorite") {
      request.params.arguments = { id: "one", favorite: 1 };
      assert.equal(dispatch(request, { writes: true })[1].result.isError, true);
    }
    request.params.arguments.confirm = true;
    assert.equal(dispatch(request, { writes: true })[1].result.isError, true);
  }
  const version = "2026-07-28";
  const modern = new ModernClient({ name: "display-test", version: "2" });
  modern.setVersionNegotiation({ mode: { pin: version } });
  try {
    await modern.connect(
      new ModernTransport(
        new URL(`http://127.0.0.1:${server.address().port}/mcp`),
      ),
    );
    assert.equal(modern.getNegotiatedProtocolVersion(), version);

    const listed = await modern.listTools();
    assert.equal(listed.ttlMs, 0);
    assert.equal(listed.cacheScope, "private");
    assert.deepEqual(
      listed.tools.map((t) => t.name),
      tools.map((t) => t.name),
    );
    for (const { name } of listed.tools) {
      const result = await modern.callTool({
        name,
        arguments: examples[name] ?? {},
      });
      assert.equal(result.structuredContent.called, name);
    }
  } finally {
    await modern.close();
  }
  const metadata = {
    "io.modelcontextprotocol/protocolVersion": version,
    "io.modelcontextprotocol/clientCapabilities": {},
  };
  const discover = {
    jsonrpc: "2.0",
    id: "probe",
    method: "server/discover",
    params: { _meta: metadata },
  };
  const headers = { version, method: discover.method };
  const [status, reply] = dispatch(discover, headers);
  assert.equal(status, 200);
  assert.equal(reply.id, "probe");
  assert.equal(reply.result.ttlMs, 0);
  assert.equal(reply.result.cacheScope, "private");
  assert.equal(reply.result.resultType, "complete");
  assert.deepEqual(reply.result.supportedVersions, [
    version,
    "2025-11-25",
    "2025-06-18",
    "2025-03-26",
  ]);
  assert.deepEqual(reply.result.capabilities, { tools: {} });
  assert.equal(
    reply.result._meta["io.modelcontextprotocol/serverInfo"].name,
    "gaggimate-display",
  );
  for (const [request, h, http, code] of [
    [discover, {}, 400, -32020],
    [discover, { ...headers, version: "2025-11-25" }, 400, -32020],
    [discover, { ...headers, method: "ping" }, 400, -32020],
    [{ ...discover, params: {} }, headers, 400, -32602],
    [{ ...discover, id: null }, headers, 400, -32600],
    [
      { ...discover, method: "missing" },
      { ...headers, method: "missing" },
      404,
      -32601,
    ],
    [
      {
        ...discover,
        params: {
          _meta: {
            ...metadata,
            "io.modelcontextprotocol/protocolVersion": "2099-01-01",
          },
        },
      },
      { ...headers, version: "2099-01-01" },
      400,
      -32022,
    ],
  ]) {
    const [status, response] = dispatch(request, h);
    assert.equal(status, http);
    assert.equal(response.error.code, code);
    assert.ok(!response.result);
  }
  for (const { name } of tools) {
    const body = {
      ...discover,
      method: "tools/call",
      params: { _meta: metadata, name, arguments: examples[name] ?? {} },
    };
    const h = { version, method: body.method, name };
    assert.equal(dispatch(body, h)[1].result.structuredContent.called, name);
    assert.equal(dispatch(body, { ...h, name: "wrong" })[1].error.code, -32020);
    assert.equal(dispatch(body, { ...h, name: "" })[1].error.code, -32020);
  }
  console.log("Modern discovery, metadata, headers, errors and calls: passed");
  console.log(
    "SDK handshake, 10 read tools, invalid arguments and writes: passed",
  );
} finally {
  await client.close();
  server.close();
}
