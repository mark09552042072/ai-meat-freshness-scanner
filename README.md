# Smart Meat Monitor

A competition demo for exploring meat-monitoring sensor data with a touchscreen, optional photo, and Gemini, OpenAI (ChatGPT), or Claude. Deliverables: repository, digital circuit diagram, and a short demonstration.

> **Safety notice:** This is an experimental student prototype, not a food-safety test. Sensors, photos, and AI responses cannot determine whether meat is safe to eat. Follow official food-handling guidance; never rely on this project to decide whether to eat food.

## Demo app

The responsive single-file app is [`index.html`](index.html). It supports:

- Offline demo mode with simulated readings (no API calls or credentials needed).
- Pasting JSON from the Arduino firmware.
- Selecting one provider or asking all configured providers in parallel for a comparison.
- Optional photo capture/upload. The browser resizes the photo to at most 1024 pixels and sends it only to the selected provider(s) through the backend. Offline demo mode does not send it anywhere.
- Safe rendering of AI text; model output is shown as **MONITOR ONLY**, never as a food-safety verdict.

The local demo is a UI preview, not an AI result. For live calls, deploy this repo to **Cloudflare Pages** so its `functions/api/analyze.js` endpoint runs. GitHub Pages serves only static files and will not run that API function.

### Live backend configuration

Set Cloudflare Pages environment secrets:

- `DEMO_TOKEN` — a long random token used by the demo UI and ESP32.
- At least one of `GEMINI_API_KEY`, `OPENAI_API_KEY`, or `ANTHROPIC_API_KEY`.

Configure the deployed app's **Backend URL** and enter the demo token in the page. For a same-origin Cloudflare Pages deployment, the endpoint defaults to `/api/analyze`. Provider keys stay in the server environment and are never sent to the browser or written into this repo. Restrict access/rate-limit the demo endpoint and rotate the token and keys after the competition. A public shared demo token is not production authentication.

All providers use the same cautious prompt. The endpoint asks models only for an educational explanation and optional visual observations; it overrides any model verdict to `MONITOR ONLY` and confidence `0`. It validates payloads, limits request/photo size, and returns errors visibly. The model names in the backend may need updating if a provider retires them.

## Sensor data

Current ESP32 JSON example:

```json
{"meat":"Chicken","gas_ppm":null,"mq137_raw":800,"mq135_raw":1200,"mq4_raw":null,"temp_c":4,"humidity":65,"sensor_flag":"MONITOR_ONLY"}
```

The app accepts the older Uno field `gas_raw` too. Gas values are uncalibrated analog counts, never ppm. Missing optional sensor values can be `null`.

MQ-137, MQ-135, and optional MQ-4 are cross-sensitive experimental sensors; DHT22 measures ambient conditions, not meat-core temperature or storage history. Photo color varies with lighting and meat type. No combination here certifies freshness or safety.

## Touchscreen hardware

The touchscreen firmware targets the ESP32-2432S028R CYD with an ADS1115, DHT22, MQ-137, and MQ-135. The ADS1115 readings and CYD pinout need to be verified against exact module/board revisions. ESP32 pins are not 5V tolerant; condition sensor outputs to remain within the ADS1115 supply/input range. Gas-sensor heaters may need a separate regulated supply with common ground.

See [touchscreen firmware](firmware/esp32_cyd_touch_monitor/esp32_cyd_touch_monitor.ino), [API contract](docs/touchscreen-ai-api-contract.md), and [competition demo guide](docs/competition-demo.md). Keep local `config.h` out of Git.

## Circuit diagram

- [Illustrative ESP32 touchscreen sensor diagram](docs/cyd-touchscreen-diagram.svg) — generic DevKit-style pin header, **diagram-only and not the exact CYD pinout**. Verify accessible pins before wiring.
- [Cirkit AI touchscreen prompt](docs/cirkit-ai-touchscreen-prompt.md)
- [Original Uno circuit prompt](docs/cirkit-ai-prompt.md)

## Legacy Uno firmware

The original Uno/Nano serial-only sketch remains at [`firmware/meat_freshness_monitor/meat_freshness_monitor.ino`](firmware/meat_freshness_monitor/meat_freshness_monitor.ino). It is separate from the ESP32 touchscreen build.
