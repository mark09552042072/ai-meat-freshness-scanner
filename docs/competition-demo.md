# Competition demo run-through (about 60 seconds)

## Before presenting

- Deploy the repository as a Cloudflare Pages project so `functions/api/analyze.js` is active.
- Set Cloudflare environment secrets: `DEMO_TOKEN` and at least one provider key (`GEMINI_API_KEY`, `OPENAI_API_KEY`, or `ANTHROPIC_API_KEY`). Gemini alone is enough for the demo.
- Create local `config.h` from `firmware/esp32_cyd_touch_monitor/config.example.h`. Set Wi-Fi, the deployed `/api/analyze` URL, the same demo token, and the HTTPS root CA.
- Confirm the CYD board pinout, ADS1115, touch calibration, sensor power, and live readings. Test one full live request before filming/presenting.
- If the live network or provider is unavailable, state that clearly; do not present a cached or fabricated answer as a live AI result.

## Demo script

1. “This is an experimental meat-monitoring prototype. Its gas sensors produce raw readings; it does not certify food safety.”
2. Tap **Chicken** on the touchscreen.
3. Tap the provider selector to choose the configured AI (Gemini, for example).
4. Tap **ANALYZE SENSOR DATA**. Briefly explain that the ESP32 sends the selected meat and sensor values to a protected backend, which calls the model without exposing the provider key in the firmware.
5. Show the explanation and storage tip on the display. Point out the fixed **MONITOR ONLY** label and the uncertainty notice.
6. Show the digital circuit diagram and repository source files.

Keep the demo to one sensor reading and one provider response. Avoid claiming the model can tell whether meat is safe to eat.
