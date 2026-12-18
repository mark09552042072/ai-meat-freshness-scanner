# Cirkit AI prompt: ESP32 CYD touchscreen build

Paste this prompt into Cirkit AI to diagram the touchscreen version. Confirm pins with the exact CYD revision before wiring; modules can vary.

```text
Draw a beginner-friendly circuit for a meat-monitoring prototype built around the common ESP32-2432S028R CYD board (2.8-inch ILI9341 TFT with XPT2046 resistive touch), an ADS1115 ADC module, a DHT22, MQ-137 analog gas sensor module, MQ-135 analog gas sensor module, and an optional MQ-4 analog gas sensor module.

Use the following intended connections, but label the CYD pinout as revision-dependent and ask the builder to verify it against the exact board:
- CYD I2C SDA GPIO22 -> ADS1115 SDA.
- CYD I2C SCL GPIO27 -> ADS1115 SCL.
- ADS1115 A0 <- MQ-137 AO through suitable voltage conditioning.
- ADS1115 A1 <- MQ-135 AO through suitable voltage conditioning.
- Optional ADS1115 A2 <- MQ-4 AO through suitable voltage conditioning.
- DHT22 DATA goes to a free, exposed CYD GPIO selected in firmware. Do not assign GPIO22 because it is used for I2C SDA in this pin plan. For a bare DHT22 add a 10 kOhm pull-up from DATA to the sensor supply; omit if breakout includes it.
- CYD integrated TFT and touch panel are on-board; do not add another display. Their SPI pins and touch CS are board-specific; show them as on-board and do not reuse their pins for sensors.
- Power the ADS1115 according to its module and ensure analog inputs never exceed its supply voltage. ESP32 GPIO is not 5V tolerant. Do not connect a gas-module AO directly unless its maximum output has been measured and is within the ADS1115 input range.
- Gas sensors may have substantial heater current. Show an adequately rated separate regulated supply if needed, with supply ground connected to CYD ground. Follow each module's required supply voltage.
- Join signal grounds and supply grounds. Do not connect 5V signals to ESP32 pins.
- USB connects CYD to a computer for programming. Wi-Fi HTTPS is used for backend communication; do not draw provider API keys on the device.

Clearly distinguish optional MQ-4. Use labels for each signal and a color legend. Add a prominent note: these are experimental environmental sensors, gas values are raw ADC counts (not ppm), and the system cannot determine whether food is safe to eat. Do not invent pin assignments for the exact CYD revision beyond the stated I2C plan. Do not claim this is a certified food-safety device.
```

The firmware's current DHT pin placeholder must be changed to a free GPIO before building; check CYD pinout and display/touch conflicts first.
