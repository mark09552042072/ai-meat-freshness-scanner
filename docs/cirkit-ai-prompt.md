# Cirkit AI circuit-diagram prompt

Copy and paste this prompt into Cirkit AI to generate a wiring diagram for the Arduino monitor.

```text
Create a clear, beginner-friendly wiring diagram for this prototype using an Arduino Uno R3, a 128x64 SSD1306 I2C OLED module (address 0x3C), a DHT22 temperature/humidity sensor, an MQ-135 gas sensor module with analog output, and two momentary push buttons.

Show these exact connections and label every wire:
- Arduino Uno 5V -> OLED VCC, DHT22 VCC, and MQ-135 module VCC. Follow the MQ-135 module's power requirements; do not connect its heater or analog output directly to a 3.3V-only input.
- Arduino Uno GND -> OLED GND, DHT22 GND, MQ-135 GND, and one terminal of each push button. Show one shared common ground.
- OLED SDA -> Arduino A4 (SDA); OLED SCL -> Arduino A5 (SCL).
- DHT22 DATA -> Arduino D2. If drawing a bare DHT22 rather than a breakout module, add a 10 kOhm pull-up resistor from DATA to 5V. Mark this resistor as unnecessary when the sensor breakout already includes a pull-up.
- MQ-135 analog AO -> Arduino A0. Leave digital DO unconnected.
- Next button's other terminal -> Arduino D3.
- Previous button's other terminal -> Arduino D4. The firmware configures D3 and D4 as INPUT_PULLUP, so each button connects its input pin to GND when pressed; do not add external pull-up resistors.

Use the Arduino Uno R3 pin names, distinguish 5V, GND, analog, and I2C wiring with a simple color legend, and keep the drawing uncluttered. Include a small note that MQ-135 is an uncalibrated broad-gas sensor: do not label its raw ADC output as ppm or present this prototype as a food-safety test. Do not invent extra components, pins, or wireless connections. The Arduino sends JSON to a computer over USB serial; show USB only as an optional connection to a computer, not as a direct wireless browser link.
```

Check the generated drawing against the actual board and sensor breakout labels before wiring. Some OLED modules use different I2C addresses, but that does not change their SDA/SCL wiring.
