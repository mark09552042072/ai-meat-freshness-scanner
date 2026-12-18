# Multi-AI Meat Freshness Monitor

A competition prototype for exploring meat-monitoring sensor data with a touchscreen and a selectable AI provider. Deliverables: source repository, digital circuit diagram, and a short live demo.

> **Safety notice:** This is an experimental monitoring demo, not a food-safety instrument. It cannot determine whether meat is safe to eat. Do not consume or discard food based solely on a sensor reading or AI response; follow established food-safety guidance.

## Competition demo overview

The ESP32 touchscreen lets the presenter choose Chicken, Beef, Pork, or Fish and select Gemini, OpenAI, or Claude. It reads the sensors, sends their values over HTTPS to a small serverless endpoint, and displays the model's explanation. The endpoint keeps provider API keys server-side. The UI always labels the result **MONITOR ONLY**; the AI is not asked to certify food as safe or spoiled.

A quick presentation checklist and 60-second run-through are in [`docs/competition-demo.md`](docs/competition-demo.md).

## Sensor choice and limitations

These sensors are enough for a demonstrator that logs experimental signals, **not enough to certify meat as safe or spoiled**. MQ-137, MQ-135, and MQ-4 are broad, cross-sensitive sensors affected by warm-up, age, airflow, temperature, humidity, other gases, and module differences. The DHT22 measures ambient conditions, not the meat's internal temperature or full storage history. A TCS34725's color readings vary with lighting, distance, and meat type.

For this short competition demo, use DHT22, MQ-137, and MQ-135; MQ-4 is optional. Treat all gas readings as raw ADC counts, not ppm. A food-safe temperature probe and controlled validation would be stronger research tools but still would not make this a certified food-safety device.

## Touchscreen hardware

- ESP32-2432S028R CYD (2.8-inch ILI9341 TFT with XPT2046 resistive touch; confirm board revision)
- ADS1115 I2C ADC
- DHT22
- MQ-137 and MQ-135 modules with analog outputs
- Optional MQ-4 module
- Regulated supply appropriate for gas-sensor heater current

**Electrical safety:** ESP32 GPIO is not 5V tolerant. Verify sensor-module analog-output levels and condition them before the ADS1115; its inputs must remain within its supply range. Gas-sensor heaters may draw substantial current; use a suitable supply and common ground. Verify all pin assignments against the exact CYD revision.

### Pin plan (verify board revision)

| Signal | Connection |
| --- | --- |
| I2C SDA/SCL | CYD GPIO22/GPIO27 to ADS1115 SDA/SCL |
| ADS1115 A0 | MQ-137 analog output through suitable voltage conditioning |
| ADS1115 A1 | MQ-135 analog output through suitable voltage conditioning |
| ADS1115 A2 | Optional MQ-4 analog output through suitable voltage conditioning |
| DHT22 DATA | GPIO32 in example firmware; confirm it is exposed/free on your board |
| CYD touch | Integrated XPT2046; common variant uses CS GPIO33 |

## Firmware and API

Touchscreen firmware: [`firmware/esp32_cyd_touch_monitor/esp32_cyd_touch_monitor.ino`](firmware/esp32_cyd_touch_monitor/esp32_cyd_touch_monitor.ino). It requires Espressif ESP32 Arduino support, ArduinoJson 7, TFT_eSPI configured for CYD, XPT2046_Touchscreen, Adafruit ADS1X15, DHT sensor library, and Adafruit Unified Sensor.

1. Install the libraries and configure TFT_eSPI for the exact CYD board.
2. Verify the pin plan, DHT22 GPIO, touch orientation, and touch calibration values.
3. Copy `firmware/esp32_cyd_touch_monitor/config.example.h` to `config.h`; fill in Wi-Fi, backend URL, a demo bearer token, and the trusted TLS CA. Never commit `config.h`.
4. Deploy the repository to Cloudflare Pages. The endpoint is [`functions/api/analyze.js`](functions/api/analyze.js).
5. In Cloudflare Pages settings, add secret `DEMO_TOKEN` (same value as device config) and at least one provider secret: `GEMINI_API_KEY`, `OPENAI_API_KEY`, or `ANTHROPIC_API_KEY`. Gemini is sufficient for a one-provider demo; configure only the provider you will show.
6. Build/upload the sketch, choose meat and provider on the touchscreen, then tap **ANALYZE SENSOR DATA**.

The API contract is documented in [`docs/touchscreen-ai-api-contract.md`](docs/touchscreen-ai-api-contract.md). The endpoint validates input, limits request size, uses HTTPS to call the selected provider, and always returns verdict `MONITOR ONLY` with confidence `0`. It requires an authorized demo token; rotate the token and provider keys after the competition. Never put provider keys in firmware or source control.

The legacy Uno serial-only sketch remains at [`firmware/meat_freshness_monitor/meat_freshness_monitor.ino`](firmware/meat_freshness_monitor/meat_freshness_monitor.ino).

## Digital circuit diagram

Use [`docs/cirkit-ai-touchscreen-prompt.md`](docs/cirkit-ai-touchscreen-prompt.md) in Cirkit AI for the CYD + ADS1115 design. The original Uno prompt remains in [`docs/cirkit-ai-prompt.md`](docs/cirkit-ai-prompt.md). Check generated wiring against actual parts before powering the circuit.

## Sample request and result

The ESP32 sends the selected meat, provider, raw gas counts, and climate values. The response includes a short explanation and practical tip, but the firmware always displays **MONITOR ONLY**. Provider output is untrusted and must not be used as a food-safety decision.

## Security and practical notes

- Keep Wi-Fi credentials, demo token, TLS configuration, and provider keys out of GitHub.
- The backend bearer token is a demo access control, not a substitute for production authentication or rate limiting. Use a unique random token and rotate after the event.
- Firmware verifies HTTPS using a configured trusted root CA; do not use insecure TLS.
- Do not use results to decide whether to eat food. Follow official handling, cooking, and storage guidance.
