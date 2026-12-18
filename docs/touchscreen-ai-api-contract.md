# ESP32 touchscreen and AI API contract

The CYD touchscreen firmware sends readings to a backend you control. It does not contain provider API keys. The backend should keep secrets server-side, validate the requested provider and meat type against allowlists, and call the selected model.

## Request

`POST /api/analyze` with `Content-Type: application/json`:

```json
{
  "provider": "gemini",
  "meat": "Chicken",
  "sensors": {
    "mq137_raw": 1234,
    "mq135_raw": 2345,
    "mq4_raw": 0,
    "gas_ppm": null,
    "temp_c": 4.2,
    "humidity": 68.0,
    "sensor_flag": "MONITOR_ONLY"
  }
}
```

The gas values are ADS1115 ADC counts, not ppm. Configure the ADS1115 gain and any voltage divider for your modules. Keep every input pin within its allowed voltage; ESP32 GPIOs are not 5V tolerant.

## Response

Return a JSON object with the following fields:

```json
{
  "verdict": "MONITOR ONLY",
  "confidence_score": 0,
  "scientific_reason": "The sensor readings are not validated to determine meat safety.",
  "zero_waste_tip": "Follow safe refrigeration and storage guidance; when unsure, discard the food."
}
```

The current display requires `verdict`, `scientific_reason`, and `zero_waste_tip`. A backend should treat sensor readings as untrusted observations, avoid certifying food as safe, and explain sensor limitations in its prompt and response. Use authenticated, rate-limited HTTPS and return a clear non-2xx status for errors.

## Hardware and firmware notes

The sketch targets the common ESP32-2432S028R CYD with ILI9341 TFT and XPT2046 resistive touch, plus an ADS1115 at I2C address `0x48`. It assumes I2C SDA GPIO22/SCL GPIO27 and the common CYD touch chip-select GPIO33; board revisions vary. Verify the display, touch, I2C and DHT pins for the actual board. The current example assigns the DHT22 to GPIO22, which conflicts with the default SDA pin: change `DHT_PIN` in the sketch to an available, exposed GPIO on the exact board before compiling/wiring. Adjust TFT_eSPI's setup for the board if required and calibrate the touch raw ranges.

MQ-137 is connected to ADS1115 A0, MQ-135 to A1, and optional MQ-4 to A2. A gas-module analog output may exceed the ADS1115's supply voltage; use a suitable divider or signal-conditioning circuit and verify module requirements. Gas-sensor heaters may need a separate regulated supply with common ground.

Install Arduino libraries: TFT_eSPI (configured for the CYD), XPT2046_Touchscreen, Adafruit ADS1X15, Adafruit Unified Sensor, DHT sensor library, and ArduinoJson 7. Copy `config.example.h` to `config.h` and configure Wi-Fi, backend URL and TLS root CA.
