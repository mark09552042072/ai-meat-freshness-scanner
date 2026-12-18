# ESP32 touchscreen and AI API contract

The touchscreen firmware sends readings to a backend you control. It does not contain provider API keys. The backend keeps secrets server-side, validates requested provider/meat values, and calls the selected model.

## Request

`POST /api/analyze` with `Content-Type: application/json` and `Authorization: Bearer <DEMO_TOKEN>`:

```json
{
  "provider": "gemini",
  "meat": "Chicken",
  "sensors": {
    "mq137_raw": 1234,
    "mq135_raw": 2345,
    "mq4_raw": null,
    "gas_ppm": null,
    "temp_c": 4.2,
    "humidity": 68.0,
    "sensor_flag": "MONITOR_ONLY"
  },
  "image": null
}
```

For optional image analysis, `image` can be `{"mime_type":"image/jpeg","data":"<base64 JPEG>"}`. The browser resizes images to at most 1024 pixels; the endpoint limits request and image sizes. Images are sent to the selected AI provider. Do not send images containing people or private material.

Gas values are ADS1115 ADC counts, not ppm. Configure gain and any voltage divider for the module. Never exceed the ADS1115's supply/input rating; ESP32 GPIO is not 5V tolerant.

## Response

```json
{
  "verdict": "MONITOR ONLY",
  "confidence_score": 0,
  "scientific_reason": "These uncalibrated readings are not validated to determine meat safety.",
  "visual_observations": "Visible color is not enough to establish food safety.",
  "zero_waste_tip": "Follow safe refrigeration and storage guidance; when unsure, discard the food."
}
```

The endpoint always overrides verdict to `MONITOR ONLY` and confidence to `0`, regardless of provider output. Visual observations are descriptive only. Configure `DEMO_TOKEN` and one or more provider API keys as Cloudflare Pages environment secrets. Use access controls/rate limits and rotate demo credentials after the event.

## Hardware and firmware notes

The sketch targets a common ESP32-2432S028R CYD with ILI9341 TFT and XPT2046 touch, plus an ADS1115 at I2C address `0x48`. It assumes I2C SDA GPIO22/SCL GPIO27 and DHT22 GPIO32; verify exposed pins and display/touch conflicts for the exact revision. Adjust TFT_eSPI setup and calibrate touch coordinates for your panel.

MQ-137 is connected to ADS1115 A0, MQ-135 to A1, optional MQ-4 to A2. A gas-module analog output may exceed the ADS1115 supply; use appropriate signal conditioning. Gas sensor heaters may need a separate regulated supply with a common ground.

Install Arduino libraries: TFT_eSPI (configured for CYD), XPT2046_Touchscreen, Adafruit ADS1X15, Adafruit Unified Sensor, and DHT sensor library. Copy `config.example.h` to local `config.h`; configure Wi-Fi, backend URL, demo token, and TLS root CA. Never commit the local config.
