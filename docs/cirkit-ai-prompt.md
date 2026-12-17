# Cirkit AI circuit-diagram prompt

Copy and paste this prompt into Cirkit AI. It asks for the baseline build and shows optional sensors as clearly marked variants.

```text
Create a clear, beginner-friendly wiring diagram for an Arduino Uno R3 meat-monitoring prototype. Use these baseline parts: Arduino Uno R3, SSD1306 128x64 I2C OLED module (address 0x3C), DHT22 temperature/humidity sensor, MQ-137 ammonia gas sensor module with analog output, MQ-135 air-quality gas sensor module with analog output, and two momentary push buttons. Also show the optional MQ-4 methane module and optional TCS34725 RGB color sensor as dashed/optional additions. Show the BME280 as an alternative to the DHT22, not as an additional climate sensor.

Show and label these connections:
- OLED SDA -> Uno A4/SDA; OLED SCL -> Uno A5/SCL.
- DHT22 DATA -> D2. For a bare DHT22, add a 10 kOhm pull-up from DATA to 5V; omit it if the breakout already includes a pull-up.
- Alternative BME280: connect VIN/VCC to the module's supported supply, GND to common GND, SDA to A4, and SCL to A5. It shares the I2C bus with the OLED. Do not connect the DHT22 at the same time when using the BME280 firmware option.
- MQ-137 analog AO -> A0.
- MQ-135 analog AO -> A1.
- Optional MQ-4 analog AO -> A2.
- For each installed gas-sensor module, connect its power and ground according to that exact module's documentation. Show a separate regulated supply if needed for the combined heater current, with supply ground connected to Arduino GND. Keep each AO signal within the Uno analog-input range (0-5V); do not connect 5V outputs to 3.3V-only boards. Leave digital DO pins unconnected.
- Optional TCS34725: VIN/VCC to its supported supply, GND to common GND, SDA to A4 and SCL to A5. It shares the I2C bus with the OLED (and BME280 if used). Show this as an optional branch.
- Next button between D3 and GND; previous button between D4 and GND. The firmware uses INPUT_PULLUP, so do not add external pull-up resistors for the buttons.
- Connect all grounds together. USB from the Uno to a computer is optional for serial JSON output; there is no direct wireless connection to the browser.

Use a color legend and avoid crossing wires where possible. Clearly distinguish the baseline DHT22 build from the BME280 alternative and optional MQ-4/TCS34725 additions. Do not invent extra pins or imply that the gas readings are ppm. Add a visible note: all gas values are uncalibrated raw ADC readings, the sensors are not selective food-spoilage tests, and this prototype cannot determine whether meat is safe to eat. Check each breakout-board pin labels and voltage requirements rather than assuming all modules use identical wiring.
```

Verify the generated drawing against the exact breakout boards before wiring. MQ sensor heater current can be substantial; do not assume an Uno USB port can safely supply multiple modules.
