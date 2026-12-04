# Cloud sync and privacy

What the scale sends, where it goes, and what is stored on the device, so that
anyone can see exactly what linking a scale to an account shares.

## An account is required to weigh

The scale works with a TigerSystem account: that is where it finds your spools and
writes their weight. Without a linked account the weigh workflow does not start
(the move from idle to scanning requires a signed-in account): the home screen shows
a red "No account" badge, and the scale reminds you to link one. Linking takes a QR
code and a tap on your phone — see [ACCOUNT-PAIRING.md](ACCOUNT-PAIRING.md).

The brand and material lookups are **local by design**: `data/id_brand.json` and
`data/id_material.json` are stored in the device's filesystem, so identifying a
tag needs no network round-trip and works with the internet down. They are
refreshed from the public
[TigerTag-RFID-Guide](https://github.com/TigerTag-Project/TigerTag-RFID-Guide)
repository at most once every 24 h.

## Signing in

Authentication goes through Firebase Auth for the `tigertag-connect` project.
Email/password and Google sign-in are both supported, from the touchscreen or the
web UI.

**What the device stores in its own NVS flash:** a Firebase refresh token, the
user ID, and the WiFi credentials. A refresh token is sufficient to obtain new
access tokens, so treat a provisioned device as holding a credential —
`Settings → Cloud → Sign out` clears it (the same thing the
`POST /api/firebase/logout` endpoint does).

**What it never stores:** your account password. Sign-in exchanges it for tokens
and it is not written to flash.

### About the API key in the source

`TIGERTAG_FIREBASE_WEB_API_KEY` in §1 is a hardcoded string, and that is correct,
not an oversight. A Firebase *Web API key* is a public project identifier that
every Firebase client application ships — the same value is served publicly by
Firebase Hosting at `/__/firebase/init.json`. It identifies the project; it does
not authorise anything on its own. Access control is enforced by Firebase
Security Rules against the signed-in user.

## What gets sent

On each completed weighing, and on a periodic heartbeat, the device writes to
Firestore under `users/{uid}/scales/{mac}`:

| Field | Why |
|-------|-----|
| Tag UIDs of the spool on the platform | identifies which spool this is |
| Net weight, gross weight, container weight | the actual measurement |
| Firmware version | so the app can tell you an update exists |
| WiFi signal strength, IP address | diagnostics shown in the app |
| Calibration factor | so a replacement device can be restored |
| Last-heartbeat timestamp | online/offline indicator |
| Battery level, charge state, power source | shown in the app; null when no battery is fitted |
| Screen state | so standby is not mistaken for a scale that went offline |

The heartbeat sends only fields that changed since the last one, with a full
snapshot on connect and periodically after that. Every field, its exact type and
what each value means: **[docs/TELEMETRY.md](TELEMETRY.md)** — the reference for
anything reading a scale rather than owning one.

Timestamps are set by the server, not the device — the ESP32 has no battery-backed
clock and needs no NTP for this.

### The weighing as a chip scan

Each completed weighing is also reported to TigerTag's analytics, the same way the
mobile app and Tiger Studio report a chip they read: one `GET` to
`api.tigertag.io/api:tigertag/analytics/tag` carrying the event as base64 JSON in
the `X-TigerTag-Analytics` header (contract v2, `docs/analytics.md` in
TigerTag-Manager). This is what puts a scale's weighings in a filament brand's
dashboard: scans per day, per country, per series.

The event carries `Operation: read`, `App` and `Reader: scale`,
`Device: TigerScale V3`, `Platform: esp32`, the firmware version, the account,
the chip's `UidHex` (and its decimal `Uid`), the spool id, the format read from
the chip (`TigerTag`, `TigerTag+`, or `unknown` for a linked maker chip), the
product, brand and material ids when the chip carries them, and the net weight.
It carries no position (`Location: "0.0,0.0"`): Xano places it from the scale's
own IP. A fresh random `EventId` per event and a `Session` per boot.

It is sent only for the scale's own weighings, after the weight is written and on
screen, never retried, and the same chip weighed again within a minute is not
reported twice. A failure is one `SCAN_EVENT FAIL` line in the log and changes
nothing else.

## Remote commands

The device polls a Firestore command queue under
`users/{uid}/scales/{mac}/commands/`, which is how the app can trigger a remote
tare, a restart, a factory reset or an OTA update. Each command's status and
progress are written back so the app can show them.

Commands are read from **your own** user document, so this is not a channel anyone
else can reach.

## The local API

The device also exposes an HTTP API on your LAN — this is what its own web UI
uses. Notably it is **unauthenticated**, which is a deliberate simplification for
a device on a home network, but worth knowing:

- Anyone on your network can read the scale's state and trigger a tare.
- `GET /api/logs` returns the last ~80 log lines.
- `POST /api/firebase/logout` clears the stored session.
- `POST /api/reset-wifi` clears the stored WiFi credentials.

If your network is one you do not fully trust, put the device on a guest VLAN.

## Handing a device to someone else

Before passing a unit on, clear both stored credentials:

- **Settings → Cloud → Sign out** (or `POST /api/firebase/logout`)
- **Settings → WiFi → Forget** (or `POST /api/reset-wifi`)

Or wipe everything, including calibration, with
`bash scripts/flash.sh --erase`.

A plain reflash does **not** clear these — NVS is preserved on purpose so that
firmware updates do not cost you your setup.

## Running against your own Firebase project

The Firebase project ID and API key are compile-time constants in §1, and the
Firestore document paths are built in §11. Pointing the firmware at a different
project means changing those constants and recreating the same document structure
plus matching security rules.

This is not a documented, supported path today — nobody has done it — so if you
try it, expect to read §11 rather than follow a recipe. A pull request adding a
verified guide would be very welcome.
