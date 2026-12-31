# GaggiMate display MCP (experimental)

Build the embedded web UI and the `display` firmware as usual. On station Wi-Fi, open **Settings → Plugins → MCP** in the WebUI. No touchscreen action, separate server or restart is required. MCP is off by default and starts read-only. Copy the URL and token into a Streamable HTTP client using `Authorization: Bearer <token>`.

The WebUI is the only settings interface. Any browser with access can reveal or copy the masked token, change write access, rotate the token or disable MCP. The status response never includes the token; revealing it requires an explicit POST with `X-MCP-Action: reveal`. Browser requests must be same-origin. The native app can omit `Origin` and uses the selected machine’s HTTP URL. Rotation revokes the old token and restores read-only access. Disabling MCP revokes the token. Tokens from earlier builds remain valid, but pre-0.6 write permissions reset to read-only because writes now include deletion.

**Trusted private LAN only.** The WebUI management endpoint does not require authentication. The browser origin check is not access control for other network clients. HTTP exposes credentials and results in transit. Do not expose this port to the internet. Clients may send retrieved data to a model provider.

`McpPlugin` registers its HTTP handler through `webui:server:register`. The management route `/api/mcp` stays available while `/mcp` returns 404 when disabled. No additional WebSocket transport is required.

The native endpoint accepts stateless POST requests (4 KiB input, Content-Length required, JSON responses without SSE). Structured tool results are limited to 8 KiB. File queries are refused during active processes or updates. The desktop simulator does not serve this transport.

## Read-only tools (10)

- `get_machine_status`: hardware, firmware, capabilities, scale availability, mode, busy state, active profile, temperature, pressure and `water`. `capabilities.addons` lists controller-reported IDs; `capabilities.gearpumpAddon` indicates ID 7, not live connection health. `water.sensor` is `switch`, `tof` or `none`. `low` requires an available reading; only calibrated, fresh distance readings include `percent`.
- `get_settings`: temperature targets and offset, pressure calibration, volumetric target mode and scale source, rate and filters. No credentials or device addresses.
- `get_diagnostics`: uptime, heap, ESP reset reason, Wi-Fi signal and controller link statistics. `warnings` lists active machine warnings and errors with `key`, `label` and `severity` (`warning` or `error`). Ignored conditions are omitted; an empty array means no active alerts.
- `get_maintenance_status`: `backflush` and `descaling` schedules, shot counts and firmware `due` flags. A zero interval disables that criterion. `sinceEpochSec` is the schedule baseline (0 if unset); the firmware may initialize it on clock sync without a cleaning cycle.
- `get_scale_status`: effective source, Bluetooth connection and optional battery percentage, hardware cell health and weights. `available` refers to a current physical reading from the selected source. `weightG` is omitted for stale, inactive or estimated sources.
- `list_profiles`: up to ten profiles with ID, label, type, selection and favorite state. Pass `nextOffset` back as `offset` for the next page.
- `get_profile`: full saved profile by `id` (defaults to `active`).
- `validate_profile`: check a full `profile` against device capabilities. An offline scale produces a warning for an otherwise valid weight-based recipe. Saving or selecting it still requires weight control.
- `list_shots`: newest first, `offset` defaults to 0, `limit` to 10 (1–20). `includeNotes: true` adds available bean, grind, dose, yield, ratio and taste fields, not free text. Use `nextOffset` when present; long rows may shorten a page. Index durations include settling; weights may be estimated.
- `get_shot`: metrics and phases for any indexed, non-deleted decimal string `id` (default `latest`). Requires a complete v7/v8 log of up to 2048 samples. Active metrics exclude settling and time-weight temperature like the Web Analyzer. Set `includeCurve: true` for up to 40 points or `includeNotes: true` for full notes. Both default to false. Request them separately if the combined result exceeds 8 KiB.

For lossless sample data call `get_shot` with `{"id":"123","rawOffset":0}`. Keep the same ID and pass `nextRawOffset` as `rawOffset` until it is absent. This mode returns up to 32 rows per page including settling, instead of the summary, notes and preview. `columns` names each integer field in `samples`: deci means divide by 10, centi and X100 by 100. `flags` is the original system bitmask in `shot_log_format.h`.

## Optional write access (7)

Turn on **Allow write access** in the plugin and refresh the MCP client tool list. This persists across reboots and affects **every client using the token**. Writes apply immediately without a device prompt. Success returns `id` and `saved: true` or `deleted: true`. Turn off write access to restore read-only mode without replacing the token. Saving or selecting profiles can reset unsaved adjustments. Notes and index writes are separate; avoid concurrent edits and check device state before retrying interrupted saves.

- `create_profile`: `profile` copied from `get_profile` without `id`, `favorite` or `selected`. Use a new label.
- `update_profile`: `id` and full replacement `profile`, not a patch. Device-managed metadata cannot be changed. Up to 12 phases, five targets per phase and 300 seconds overall, subject to the 4 KiB request limit. Weight targets require volumetric capability. System profiles cannot be edited or selected.
- `select_profile`: saved user profile `id`.
- `set_profile_favorite`: saved user profile `id` and Boolean `favorite`, subject to the existing favorites limit.
- `delete_profile`: permanently remove one supported user profile and its image. Active, startup and system profiles are protected.
- `delete_shot`: permanently remove a single indexed shot and its notes, including older shots. No `latest` or bulk deletion.
- `update_shot_notes`: one of the newest 20 shots, decimal string `id` and a nonempty `patch` with `notes`, `beanType`, `grindSetting`, `doseIn`/`doseOut` (gram strings), `balanceTaste` (`balanced`, `sour`, `bitter`) or integer `rating` (0–5).

For both deletes, send the same explicit string in `id` and `confirmId`. This guards against accidental calls, **not** against malicious clients. Require user approval in your MCP client. Deletion is not transactional; check device state on failure.

### Protocol and compatibility

The display targets [MCP 2026-07-28 Streamable HTTP](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http). Each POST must accept both `application/json` and `text/event-stream`; the display returns JSON, not an SSE stream. The device limits tool execution to 12 calls per one-second window. Authentication uses a locally configured bearer token, not OAuth discovery.

Modern clients can call `server/discover` or go directly to `tools/list` or `tools/call`. Send `MCP-Protocol-Version: 2026-07-28`, `Mcp-Method` matching the method, and `Mcp-Name` for tool calls. Each request must include the version and client capabilities in `params._meta`. Example discovery body:

```json
{
  "jsonrpc": "2.0", "id": 1, "method": "server/discover",
  "params": {"_meta": {
    "io.modelcontextprotocol/protocolVersion": "2026-07-28",
    "io.modelcontextprotocol/clientCapabilities": {}
  }}
}
```

Handshake clients can still use `initialize` with `2025-11-25`, `2025-06-18` or `2025-03-26`. The protocol harness exercises the v1 handshake and the v2 client pinned to 2026-07-28, including discovery, cache metadata and all tool calls. Neither replaces testing the actual ESP32 HTTP handler.

## Display tests

Node.js 24.2+ and npm are only needed for the test clients. After building `display`, run from the repository root:

```sh
npm ci --prefix mcp
c++ -std=c++17 -I.pio/libdeps/display/ArduinoJson/src mcp/test/display_protocol.cpp -o .pio/display-protocol
npm test --prefix mcp
c++ -std=c++17 -I.pio/libdeps/display/ArduinoJson/src mcp/test/display_shot.cpp -o .pio/display-shot
.pio/display-shot
c++ -std=c++17 -I.pio/libdeps/display/ArduinoJson/src mcp/test/display_history.cpp -o .pio/display-history && .pio/display-history
c++ -std=c++17 -I.pio/libdeps/display/ArduinoJson/src mcp/test/display_profiles.cpp -o .pio/display-profiles && .pio/display-profiles
# Optional: replay a local v7/v8 recording through the native analyzer.
.pio/display-shot --stdin < recording.slog
```

This checks the firmware dispatcher with the MCP SDK and mock tool data, not the ESP32 HTTP handler. For an idle, enabled, read-only device use `node mcp/check-hardware.mjs gaggimate.local --existing < /path/to/private-token-file`. Verify the hostname and device identity before sending credentials. This mode does not change the token or configuration. Both modes require an active profile and a complete recent shot log for the latest shot. The test reports the MCP server version, validates a time-only draft and checks profile summaries and the latest shot curve. This does not test persistence or write operations.

For the 0.3.1 regression check, use an idle machine with an active weight-target brew profile and no weight control available. Run `node mcp/check-hardware.mjs gaggimate.local --existing --expect-offline-scale < /path/to/private-token-file`. Both clients validate the active profile instead of the draft and require a weight-control warning. No changes are saved.
