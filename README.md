# Multi-AI Meat Freshness Monitor

A mobile-friendly prototype that combines sensor telemetry with a touchscreen interface and Gemini, OpenAI, or Anthropic Claude analysis through a backend API.

> **Safety notice:** This is an experimental monitoring demo, not a food-safety instrument. It cannot determine whether meat is safe to eat. Do not consume or discard food based solely on a sensor reading or AI response; follow established food-safety guidance.

## Are these sensors enough?

**No sensor combination listed here is enough to certify meat as safe or spoiled.** MQ-137, MQ-135, and MQ-4 are broad, cross-sensitive gas sensors. Their analog outputs are affected by warm-up, age, airflow, temperature, humidity, module differences, and other gases. They need calibration against known conditions, and even calibrated readings are not a validated food-safety test. A DHT22 or BME280 measures air conditions, not necessarily the meat's internal temperature or its time-temperature history. A TCS34725 measures reflected color, which varies with lighting, distance, surface moisture, and meat type.

For an exploratory prototype, start with a DHT22 plus MQ-137 and MQ-135; that supports trend logging, not an eating decision. Treat MQ-4 and TCS34725 as optional experiments. A food-safe temperature probe and controlled study can provide stronger evidence but do not make this a certified device.

## How the system works

1. **ESP32 CYD touchscreen** lets the user choose Chicken, Beef, Pork, or Fish and cycle between Gemini, OpenAI, and Claude.
2. **Sensors** are sampled locally; gas values are raw ADS1115 counts and climate values come from the DHT22.
3. **Wi-Fi** sends selected meat, provider, and sensor values over verified HTTPS to a backend endpoint.
4. **Backend** stores provider secrets, validates input and invokes the chosen AI model.
5. **Touchscreen** displays the response with a monitoring-only warning.

The previous Uno firmware remains available for serial-only testing. The touchscreen firmware targets a CYD ESP32-2432S028R and is separate; it is not a drop-in Uno sketch.

## Touchscreen build (recommended next hardware)

### Parts

- ESP32-2432S028R CYD (2.8-inch ILI9341 display with XPT2046 resistive touch; confirm exact revision)
- ADS1115 I2C ADC module
- DHT22
- MQ-137 and MQ-135 analog-output modules
- Optional MQ-4 analog-output module
- Regulated supply sized for the gas sensor module heater current

### Important electrical cautions

ESP32 GPIO is **not 5V tolerant**. Verify gas module analog-output range and use a divider/signal conditioning before the ADS1115 if needed. The ADS1115 must not be exposed to input voltages above its supply. Give gas heaters an appropriately rated supply and tie grounds together. Check the CYD revision's exposed pins and avoid pins used by the TFT, touch controller, flash, or boot functions.

### Pin plan (verify with the exact CYD revision)

| Signal | Connection |
| --- | --- |
| CYD I2C SDA/SCL | GPIO22/GPIO27 (OLED is not used in this build) |
| ADS1115 A0 | MQ-137 analog output through suitable voltage conditioning |
| ADS1115 A1 | MQ-135 analog output through suitable voltage conditioning |
| ADS1115 A2 | Optional MQ-4 analog output through suitable voltage conditioning |
| DHT22 DATA | An exposed free GPIO; set `DHT_PIN` in the sketch (do not use GPIO22 if it is SDA) |
| CYD touch controller | XPT2046 CS GPIO33 on the common variant; display/touch pins vary by board |

### Firmware setup

The CYD sketch is [`firmware/esp32_cyd_touch_monitor/esp32_cyd_touch_monitor.ino`](firmware/esp32_cyd_touch_monitor/esp32_cyd_touch_monitor.ino). The sketch requires ArduinoJson 7, TFT_eSPI (configured for your CYD), XPT2046_Touchscreen, Adafruit ADS1X15, DHT sensor library, and Adafruit Unified Sensor.

1. Install Espressif's ESP32 Arduino board package and the libraries above.
2. Verify and set the pin constants for your exact board. The example currently needs `DHT_PIN` changed to a free GPIO because GPIO22 is also the default I2C SDA.
3. Configure TFT_eSPI for the CYD's ILI9341 pinout, if not already configured.
4. Copy `config.example.h` to `config.h`; enter Wi-Fi credentials, your HTTPS backend URL, and the trusted CA certificate. Keep `config.h` out of source control.
5. Calibrate touch min/max values in the sketch for the display rotation.
6. Upload the sketch. Select a meat type and AI provider on the display, then tap **ANALYZE SENSOR DATA**.

The client sends a POST request as specified in [`docs/touchscreen-ai-api-contract.md`](docs/touchscreen-ai-api-contract.md). A compatible backend must be deployed and reachable before AI analysis can work. Do not embed Gemini/OpenAI/Claude API keys in the ESP32 firmware.

## Original Uno serial firmware

The earlier Uno/Nano sketch remains at [`firmware/meat_freshness_monitor/meat_freshness_monitor.ino`](firmware/meat_freshness_monitor/meat_freshness_monitor.ino). It supports the OLED and sensor options described in that sketch, but not the CYD touch UI or Wi-Fi API calls.

## Cirkit AI diagram

Use [`docs/cirkit-ai-prompt.md`](docs/cirkit-ai-prompt.md) for the Uno circuit. The CYD/ADS1115 build has a separate prompt in [`docs/cirkit-ai-touchscreen-prompt.md`](docs/cirkit-ai-touchscreen-prompt.md). Verify generated wiring against your exact hardware revision before powering it.

## Sensor limitations

- MQ-137 is commonly marketed for ammonia response, MQ-135 for broad air-quality gases, and MQ-4 for methane. None is a selective, validated meat-spoilage detector; module versions and cross-sensitivity vary.
- DHT22/BME280 ambient readings do not establish the meat's internal temperature or its storage history.
- TCS34725 readings depend on consistent geometry and lighting and cannot independently establish spoilage.
- Raw gas ADC numbers cannot be compared directly across modules or treated as concentration. Calibration against controlled reference gases is not food-safety validation.
- Test only with safe, controlled samples, document conditions, compare with an appropriate independent reference method, and do not taste experimental samples.

## Security notes

- Keep Wi-Fi credentials and provider API keys out of GitHub. Rotate anything accidentally exposed.
- Use a backend to hold provider credentials, validate input, and enforce rate limits.
- The ESP32 firmware verifies HTTPS using a configured trusted root CA; do not replace this with an insecure TLS mode.
- Treat model output as untrusted text and render it safely in any browser interface.
