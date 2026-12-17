#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

#define DHT_PIN 2
#define DHT_TYPE DHT22
#define MQ135_PIN A0
#define BUTTON_NEXT_PIN 3
#define BUTTON_PREVIOUS_PIN 4

const unsigned long SENSOR_INTERVAL_MS = 2000;
const unsigned long SERIAL_INTERVAL_MS = 5000;
const unsigned long BUTTON_DEBOUNCE_MS = 30;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHT_PIN, DHT_TYPE);

struct DebouncedButton {
  uint8_t pin;
  bool lastReading;
  bool stableState;
  unsigned long lastChangeMs;

  explicit DebouncedButton(uint8_t buttonPin)
      : pin(buttonPin), lastReading(HIGH), stableState(HIGH), lastChangeMs(0) {}

  bool wasPressed() {
    const bool reading = digitalRead(pin);
    const unsigned long now = millis();

    if (reading != lastReading) {
      lastReading = reading;
      lastChangeMs = now;
    }

    if (now - lastChangeMs >= BUTTON_DEBOUNCE_MS && reading != stableState) {
      stableState = reading;
      return stableState == LOW;
    }

    return false;
  }
};

DebouncedButton nextButton(BUTTON_NEXT_PIN);
DebouncedButton previousButton(BUTTON_PREVIOUS_PIN);

const char* const MEAT_TYPE = "Chicken";
int screenPage = 0;
int gasRaw = 0;
float temperatureC = NAN;
float humidityPercent = NAN;
unsigned long lastSensorReadMs = 0;
unsigned long lastSerialPrintMs = 0;

void readSensors() {
  gasRaw = analogRead(MQ135_PIN);
  temperatureC = dht.readTemperature();
  humidityPercent = dht.readHumidity();
}

void printMeasurementOrNull(float value) {
  if (isnan(value) || isinf(value)) {
    Serial.print(F("null"));
  } else {
    Serial.print(value, 1);
  }
}

void printJsonReading() {
  Serial.print(F("{\"meat\":\""));
  Serial.print(MEAT_TYPE);
  Serial.print(F("\",\"gas_ppm\":null,\"gas_raw\":"));
  Serial.print(gasRaw);
  Serial.print(F(",\"temp_c\":"));
  printMeasurementOrNull(temperatureC);
  Serial.print(F(",\"humidity\":"));
  printMeasurementOrNull(humidityPercent);
  Serial.print(F(",\"sensor_flag\":\""));
  if (isnan(temperatureC) || isnan(humidityPercent)) {
    Serial.print(F("DHT_ERROR"));
  } else {
    Serial.print(F("MONITOR_ONLY"));
  }
  Serial.println(F("\"}"));
}

void drawMonitoringPage() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("MEAT MONITOR - DEMO"));
  display.println(F("--------------------"));
  display.print(F("Type: "));
  display.println(MEAT_TYPE);
  display.print(F("MQ-135 raw: "));
  display.println(gasRaw);
  display.print(F("Temperature: "));
  if (isnan(temperatureC)) {
    display.println(F("sensor error"));
  } else {
    display.print(temperatureC, 1);
    display.println(F(" C"));
  }
  display.print(F("Humidity: "));
  if (isnan(humidityPercent)) {
    display.println(F("sensor error"));
  } else {
    display.print(humidityPercent, 1);
    display.println(F(" %"));
  }
}

void drawSafetyPage() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("MONITORING ONLY"));
  display.println(F("--------------------"));
  display.println(F("Not a food-safety test."));
  display.println(F("Sensors cannot prove"));
  display.println(F("meat is safe to eat."));
  display.println();
  display.println(F("Follow food-safety"));
  display.println(F("guidance; when unsure,"));
  display.println(F("discard the food."));
}

void drawScreen() {
  display.clearDisplay();
  if (screenPage == 0) {
    drawMonitoringPage();
  } else {
    drawSafetyPage();
  }
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_NEXT_PIN, INPUT_PULLUP);
  pinMode(BUTTON_PREVIOUS_PIN, INPUT_PULLUP);
  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println(F("ERROR: OLED initialization failed"));
    while (true) {
      delay(1000);
    }
  }

  readSensors();
  drawScreen();
  printJsonReading();
  lastSensorReadMs = millis();
  lastSerialPrintMs = millis();
}

void loop() {
  const unsigned long now = millis();
  bool pageChanged = false;

  if (nextButton.wasPressed() || previousButton.wasPressed()) {
    screenPage = (screenPage + 1) % 2;
    pageChanged = true;
  }

  if (now - lastSensorReadMs >= SENSOR_INTERVAL_MS) {
    lastSensorReadMs = now;
    readSensors();
    pageChanged = true;
  }

  if (pageChanged) {
    drawScreen();
  }

  if (now - lastSerialPrintMs >= SERIAL_INTERVAL_MS) {
    lastSerialPrintMs = now;
    printJsonReading();
  }
}
