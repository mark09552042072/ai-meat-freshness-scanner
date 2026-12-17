# Multi-AI Meat Freshness Monitor

A mobile-friendly prototype that combines Arduino sensor telemetry with Gemini, OpenAI, or Anthropic Claude. The system can display live measurements on a 128x64 OLED and send a structured reading to a selected AI provider for a freshness verdict.

> **Safety notice:** This is a hackathon demonstration, not a food-safety instrument or a substitute for smell, appearance, time, storage temperature, and food-safety guidelines. The MQ-135 raw reading cannot prove that meat is fresh or spoiled. Never eat meat based on an AI or sensor verdict alone.

## What it does

The project has three parts:

1. **Arduino Uno/Nano** reads an MQ-135 and DHT22.
2. **SSD1306 OLED** shows a monitoring summary and a safety notice.
3. **Browser app** sends a JSON reading to Gemini, OpenAI, or Claude and displays its structured response.

## Hardware

| Part | Arduino connection |
| --- | --- |
| DHT22 temperature/humidity sensor | DATA to D2, VCC to 5 V, GND to GND |
| MQ-135 gas sensor | A0, VCC to 5 V, GND to GND |
| SSD1306 128x64 I2C OLED | SDA/SCL; default address `0x3C` |
| Next button | D3 to GND, using `INPUT_PULLUP` |
| Previous button | D4 to GND, using `INPUT_PULLUP` |

For breadboard wiring, add a 10 kOhm pull-up between the DHT22 DATA pin and 5 V if your breakout board does not already provide one. Use a suitable MQ-135 supply and warm-up arrangement according to its breakout-board documentation.

## Arduino setup

1. Install these Arduino IDE libraries:
   - Adafruit SSD1306
   - Adafruit GFX
   - DHT sensor library
   - Adafruit Unified Sensor
2. Add the provided sketch to an Arduino Uno or Nano sketchbook.
3. Confirm the OLED I2C address, commonly `0x3C`.
4. Select the correct board and serial port.
5. Upload the sketch.
6. Open Serial Monitor at **115200 baud**.

The sketch sends a JSON object every five seconds:

```json
{
  "meat": "Chicken",
  "gas_ppm": null,
  "gas_raw": 195,
  "temp_c": 26.5,
  "humidity": 76,
  "sensor_flag": "MONITOR_ONLY"
}
```

The OLED cycles through monitoring information and a safety notice every time the Next or Previous button is pressed.

## Browser app setup

1. Save the single-page app as `index.html`.
2. Open it in a browser, or serve it locally:

   ```bash
   python3 -m http.server 8000
   ```

3. Visit `http://localhost:8000`.
4. Choose Gemini, OpenAI, or Claude.
5. Enter an API key for the selected provider.
6. Paste an Arduino JSON reading.
7. Select **Analyze Meat Freshness**.

The API key is held only in the browser page's memory and is not written to localStorage or GitHub. Reopening or refreshing the page removes it.

### Provider endpoints and models

| Provider | Model | API request |
| --- | --- | --- |
| Gemini | `gemini-2.5-flash` | Gemini generateContent API |
| OpenAI | `gpt-4o-mini` | OpenAI chat completions API |
| Claude | `claude-3-5-haiku-latest` | Anthropic messages API |

Provider availability, model names, billing, CORS, and browser API support can change. Prefer a backend proxy for a real deployment because browser applications expose API requests and keys to the device operator.

## Prompt and response format

The browser sends a system instruction that requires one raw JSON object with exactly these fields:

```json
{
  "verdict": "SAFE & FRESH",
  "confidence_score": 90,
  "scientific_reason": "Temperature and humidity describe storage conditions; MQ-135 is not a validated meat-spoilage measurement.",
  "zero_waste_tip": "Keep the meat refrigerated and cook or freeze it before the recommended storage deadline."
}
```

Allowed verdict values are:

- `SAFE & FRESH`
- `COOK IMMEDIATELY`
- `SPOILED - DO NOT EAT`

`confidence_score` must be a number from 0 to 100. The browser removes accidental Markdown code fences before parsing the response.

## Arduino-to-browser workflow

```text
DHT22 + MQ-135
      |
      v
Arduino reads ADC, temperature, and humidity
      |
      v
OLED shows live status
      |
      v
Serial JSON is copied or parsed into the browser
      |
      v
Gemini / OpenAI / Claude receives the reading
      |
      v
Browser parses and displays JSON
```

## Validating the prototype

1. With the Arduino disconnected from a serial application, verify the OLED is readable.
2. Open Serial Monitor and confirm valid JSON is emitted.
3. Test sensor-error behavior by disconnecting DHT22 briefly: temperature and humidity should report `null`.
4. In the browser, test each provider with a known JSON value.
5. Test malformed JSON and missing API keys; both should produce visible errors.
6. Keep `gas_ppm` as `null` until the MQ-135 has been characterized and calibrated for the target environment.

## Sensor limitations

The MQ-135 measures a broad set of oxidizing/reducing gases and ambient air quality. Its ADC reading varies with:

- Sensor warm-up and age
- Ambient humidity and temperature
- Airflow
- Cross-sensitivity to unrelated gases
- Reference-gas concentration
- Sensor manufacturing differences

The included sketch reports `gas_raw`, not calibrated `gas_ppm`. Converting the ADC value to ppm requires controlled calibration and is not sufficient to identify edible versus spoiled meat. Smell can also be unreliable, and an apparently normal sensor result does not override evidence of unsafe storage or food-handling practice.

## Security notes

- Do not commit provider keys to source control.
- Do not publish browser-based keys as public demo credentials.
- Rotate keys immediately if a key may have been exposed.
- Direct browser access to Anthropic requires the provider-specific browser-access header and may be restricted or unavailable on some deployment origins.
- A backend service should keep secrets server-side, validate input, enforce rate limits, and control provider CORS behavior.
- Sanitize AI output before inserting it into HTML. The example app should use text escaping or DOM APIs for untrusted provider text, especially if it is deployed publicly.
