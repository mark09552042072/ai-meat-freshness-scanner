# Multi-AI Meat Freshness Monitor

A mobile-friendly prototype that combines Arduino sensor telemetry with Gemini, OpenAI, or Anthropic Claude. The system can display live measurements on a 128x64 OLED and send a structured reading to a selected AI provider.

> **Safety notice:** This is an experimental monitoring demo, not a food-safety instrument. It cannot determine whether meat is safe to eat. Do not consume or discard food based solely on a sensor reading or AI response; follow established food-safety guidance.

## Are these sensors enough?

**No sensor combination listed here is enough to certify meat as safe or spoiled.** MQ-137, MQ-135, and MQ-4 are broad, cross-sensitive gas sensors. Their analog outputs are affected by warm-up, age, airflow, temperature, humidity, module differences, and other gases. They need calibration against known conditions, and even calibrated readings are not a validated food-safety test. A DHT22 or BME280 measures air conditions, not necessarily the meat's internal temperature or its time-temperature history. A TCS34725 measures reflected color, which varies with lighting, distance, surface moisture, and meat type.

For an exploratory prototype, start with a DHT22 (or BME280) plus MQ-137 and MQ-135; that is enough to log multiple environmental signals and investigate trends, not to make an eating decision. Treat MQ-4 and TCS34725 as optional experiments only when you have a clear hypothesis and a controlled test plan. If temperature history is important, measure it with a suitably placed, food-safe temperature probe. A credible spoilage study also needs repeatable sampling, calibration, safe handling, reference measurements, and expert validation.

## What it does

1. **Arduino Uno/Nano** reads gas-sensor ADC values and temperature/humidity.
2. **SSD1306 OLED** displays raw readings and a monitoring-only warning.
3. **USB Serial** emits a JSON line for manual copy/paste into a browser AI app.
4. **Browser app** can request a structured response from Gemini, OpenAI, or Claude; the model is not a food-safety authority.

The firmware does not connect directly to a phone or the internet. It sends readings over USB serial.

## Hardware and pinout

Baseline build: Arduino Uno R3, SSD1306 I2C OLED, DHT22, MQ-137, MQ-135, and two momentary push buttons. Optional additions: MQ-4 and TCS34725. Use either DHT22 or BME280 for climate sensing; the BME280 shares the I2C bus with the OLED.

| Part | Arduino connection |
| --- | --- |
| DHT22 DATA (default climate sensor) | D2; bare sensor needs 10 kOhm DATA-to-5V pull-up unless board includes one |
| BME280 (alternative; firmware option) | SDA to A4, SCL to A5; shares I2C with OLED |
| MQ-137 analog AO | A0 |
| MQ-135 analog AO | A1 |
| Optional MQ-4 analog AO | A2 |
| SSD1306 128x64 I2C OLED | SDA to A4, SCL to A5; default address `0x3C` |
| Optional TCS34725 | SDA to A4, SCL to A5; shares I2C with OLED |
| Next button | D3 to GND, using `INPUT_PULLUP` |
| Previous button | D4 to GND, using `INPUT_PULLUP` |

Connect all grounds together. Check the exact breakout labels and supply requirements. MQ sensor heaters can draw substantial current; use an adequately rated regulated supply when needed and connect its ground to Arduino GND. Keep gas-module AO signals within the Arduino's analog-input voltage range; never feed a 5 V signal into a 3.3 V-only input.

## Arduino firmware

The sketch is [`firmware/meat_freshness_monitor/meat_freshness_monitor.ino`](firmware/meat_freshness_monitor/meat_freshness_monitor.ino).

1. Install the Arduino IDE libraries:
   - Adafruit SSD1306
   - Adafruit GFX
   - DHT sensor library (when using DHT22)
   - Adafruit Unified Sensor
   - Adafruit BME280 Library (only when enabling BME280)
   - Adafruit TCS34725 (only when enabling TCS34725)
2. Open the sketch in Arduino IDE and select an Arduino Uno or Nano.
3. At the top of the sketch, set `USE_BME280` to `1` to use a BME280 instead of the DHT22. Set `ENABLE_MQ4` and/or `ENABLE_TCS34725` to `1` only if those sensors are connected.
4. Confirm the OLED and BME280 I2C addresses (`0x3C` and `0x76` by default) and verify module power requirements.
5. Upload the sketch and open Serial Monitor at **115200 baud**.

Sensors are sampled about every two seconds; a JSON line is emitted every five seconds. The OLED cycles through raw gas/climate readings, optional color-sensor information, and a safety warning.

Example with optional sensors disabled:

```json
{"meat":"Chicken","gas_ppm":null,"mq137_raw":195,"mq135_raw":312,"mq4_raw":null,"temp_c":26.5,"humidity":76.0,"color_r":null,"color_g":null,"color_b":null,"color_clear":null,"sensor_flag":"MONITOR_ONLY"}
```

`mq137_raw`, `mq135_raw`, and optional `mq4_raw` are ADC values, not ppm. `gas_ppm` intentionally stays `null`. TCS34725 values are raw RGBC counts, not calibrated meat-color measurements. Failed climate or enabled color-sensor readings set `sensor_flag` to `SENSOR_ERROR`; otherwise it remains `MONITOR_ONLY`.

## Circuit diagram prompt

Use [`docs/cirkit-ai-prompt.md`](docs/cirkit-ai-prompt.md) in Cirkit AI. It describes the baseline pinout, BME280 alternative, optional sensors, shared I2C lines, supply/ground cautions, and the limitations of raw readings. Verify the generated drawing against your exact modules before wiring.

## Browser app setup

1. Open or serve the browser app's `index.html`:

   ```bash
   python3 -m http.server 8000
   ```

2. Visit `http://localhost:8000`, choose a provider, and enter its API key.
3. Copy a JSON line from Serial Monitor into the app and submit it.

The browser prompt must be updated to include `mq137_raw`, `mq135_raw`, optional `mq4_raw`, and optional color fields; the earlier prompt that only interpolates `gas_ppm` will ignore these new readings. The API key should not be committed or stored in browser storage. A backend proxy is safer for a deployed application.

## Sensor limitations and validation

- MQ-137 is commonly marketed for ammonia response, MQ-135 for broad air-quality gases, and MQ-4 for methane. None is a selective, validated meat-spoilage detector; module versions and cross-sensitivity vary.
- DHT22/BME280 ambient readings do not establish the meat's internal temperature or how long it has been outside safe storage conditions.
- TCS34725 readings depend on consistent geometry and lighting and cannot independently establish spoilage.
- Raw gas ADC numbers cannot be compared directly across modules or treated as concentration. Calibration against controlled reference gases is not the same as validating food-safety decisions.
- Test only with safe, controlled samples, document environmental conditions, and compare readings with an appropriate independent reference method. Do not taste experimental samples.

## Security notes

- Do not commit provider API keys; rotate any key that may have been exposed.
- Direct browser API calls expose keys to the browser operator and may be restricted by provider CORS settings. Use a backend for real deployments.
- Treat model output as untrusted text and render it with text-safe DOM APIs, not unsanitized `innerHTML`.
