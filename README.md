# PulsePonics

**Automated real-time hydroponics telemetry and alerting.** An ESP32 reads pH, EC, water temperature and air conditions and publishes them over MQTT. A Python FastAPI backend authenticates devices, stores every reading in MySQL, checks per-device alert thresholds and pushes updates over WebSocket. A React dashboard shows each user their own devices live.

```text
ESP32 (DS18B20 water temp, pH module)              React dashboard (npm run dev)
        │ MQTT 1883, username/password                    │  HTTPS + WSS
        ▼                                                 ▼
   Mosquitto ──► FastAPI backend ──► MySQL          Vite dev proxy :5173
                     │  thresholds → alerts               │
                     └──── WebSocket push ◄───────────────┘
        └──────────────── docker compose on this computer ────────────────┘
```

## Repository layout

| Path | What it is |
|---|---|
| `pulse-hardware/` | ESP32 firmware (PlatformIO / C++). Its README defines the MQTT contract. |
| `pulse-backend/` | FastAPI (Python 3.12) API: auth, devices, ingestion (MQTT + HTTP), thresholds, alerts, WebSocket. Interactive OpenAPI docs at `/docs`. [API reference](pulse-backend/API_DOCUMENTATION.md) |
| `pulse-frontend/` | React 19 + TypeScript + Tailwind CSS 4 + Recharts dashboard. Runs locally with `npm run dev`. |
| `pulse-simulator/` | Stand-in for the ESP32 (Go), speaking the exact same MQTT contract. |
| `deploy/` | Mosquitto config and entrypoint (users + ACL). |
| `docker-compose.yml` | MySQL 8.4, Mosquitto, FastAPI backend, plus the optional simulator (`sim` profile). |
| `scripts/smoke-test.sh` | 38 end-to-end checks against a running stack. |

## Features

- **Accounts:** email + password (bcrypt with dummy hash for timing attack prevention), 15-minute JWT access tokens, rotating 7-day refresh tokens with reuse detection, change password (signs out other sessions), delete account.
- **Devices:** each user registers their ESP32s by `DEVICE_ID`. One device belongs to one user; users only ever see their own data. Telemetry from unregistered IDs is dropped.
- **Ingestion:** MQTT (`hydroponics/{device_id}/telemetry`, QoS 1) exactly as the firmware sends it, plus `POST /api/readings` with a per-device API key for testing. Duplicate retries (same `recorded_at`) are stored once.
- **Alerts:** per-device min/max for every metric, editable in the dashboard, with sensible defaults. Alerts open when a reading leaves the band and resolve with 5% hysteresis deadband, and can be acknowledged. Pushed live over WebSocket.
- **Dashboard:** live device list, per-device cards with threshold state, charts with 1h/6h/24h/7d/30d ranges (dynamically downsampled server-side for long ranges), outage gaps, threshold bands, recent readings, alerts.

## Quick start (local)

Requirements: Docker Desktop, Node 22+ (for the frontend), Python 3.12+ (if running backend locally).

```bash
cp .env.example .env            # then replace every change-me (openssl rand -hex 32)
docker compose up -d --build    # MySQL :3307, Mosquitto :1883, backend :8080
curl localhost:8080/api/healthz # {"status":"ok"}

cd pulse-frontend
npm install
npm run dev                     # http://localhost:5173 (proxies /api to :8080)
```

Interactive API documentation is immediately available locally at:
- Swagger UI: `http://localhost:8080/docs`
- ReDoc: `http://localhost:8080/redoc`

Then sign up in the dashboard, and register a device:

- **Real ESP32:** register its `DEVICE_ID` (`esp32-01` in `config.h`), then set `MQTT_HOST` (this computer's Wi-Fi IP, `ipconfig getifaddr en0` on a Mac), `MQTT_USER` and `MQTT_PASSWORD` (the `MQTT_DEVICE_*` values from `.env`) in `pulse-hardware/include/secrets.h` and flash it.
- **No hardware:** register `esp32-sim-01`, then `docker compose --profile sim up -d simulator`.

Verify everything end to end at any time:

```bash
./scripts/smoke-test.sh
```

## ESP32 on your local network

The ESP32 talks to the Mosquitto container on this computer, so both must be on the same Wi-Fi network (or the same phone hotspot).

1. Find this computer's IP: `ipconfig getifaddr en0` (Mac). It changes when you switch networks, so check it again if the ESP32 shows `MQTT FAILED (err -3)`.
2. In `pulse-hardware/include/secrets.h`:
   ```cpp
   #define MQTT_HOST     "192.168.1.50"       // this computer's IP
   #define MQTT_PORT     1883
   #define MQTT_USER     "pulse-device"       // MQTT_DEVICE_USERNAME from .env
   #define MQTT_PASSWORD "<MQTT_DEVICE_PASSWORD from .env>"
   ```
3. If macOS asks whether Docker may accept incoming connections, allow it.

## Testing

| Suite | Command | Notes |
|---|---|---|
| Backend unit tests | `cd pulse-backend && pytest tests/ -v` | Pytest async tests for auth, alerts, readings, middleware |
| Frontend unit tests | `cd pulse-frontend && npm test` | Vitest: metrics formatting, status classifier, outage gaps |
| Firmware math tests | `cd pulse-hardware && pio test -e native` | Unity tests: Nernst pH compensation, EC temp math |
| End-to-end (running stack) | `./scripts/smoke-test.sh` | 38 integration assertions against running API and broker |

## Status

| Area | Status |
|---|---|
| Local stack (Docker Compose: Mosquitto, MySQL 8.4, FastAPI) | Done |
| Backend: FastAPI (Python 3.12), SQLAlchemy 2.0 Asyncio, auth, devices, MQTT + HTTP, thresholds, alerts, WebSocket | Done |
| Frontend: React 19, TypeScript, Tailwind 4, Recharts, live WebSocket sync | Done |
| Firmware: DS18B20, Wi-Fi, NTP, MQTT QoS 1 with credentials | Done |
| Firmware: pH module on the ESP32 ADC (GPIO 34) | Wired, needs calibration |
| Firmware: BME280, EC | Planned (see `pulse-hardware/README.md`) |
| External notifications (Telegram / email) | Planned |
| MQTT over TLS (8883) | Planned |

## Security notes

This is a student project that runs on one computer:

- MQTT uses username/password over plain TCP on 1883. All devices share one login; the backend enforces device ownership and topic/payload consistency.
- Refresh tokens live in `localStorage`. Access tokens stay in memory only.
- Never commit `.env` or `pulse-hardware/include/secrets.h`. Submit code with `git archive`, not a zip of the working folder.
