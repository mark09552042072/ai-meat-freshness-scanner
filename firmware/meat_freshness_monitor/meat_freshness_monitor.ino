#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// Set to 1 to use a BME280 instead of the DHT22.
#define USE_BME280 0
// Optional sensors; enable only when installed and wired as documented.
#define ENABLE_MQ4 0
#define ENABLE_TCS34725 0

#if USE_BME280
#include <Adafruit_BME280.h>
#else
#include <DHT.h>
#endif

#if ENABLE_TCS34725
#include <Adafruit_TCS34725.h>
#endif

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C
#define BME280_I2C_ADDRESS 0x76

#define DHT_PIN 2
#define DHT_TYPE DHT22
#define MQ137_PIN A0
#define MQ135_PIN A1
#define MQ4_PIN A2
#define BUTTON_NEXT_PIN 3
#define BUTTON_PREVIOUS_PIN 4

const unsigned long SENSOR_INTERVAL_MS = 2000;
const unsigned long SERIAL_INTERVAL_MS = 5000;
const unsigned long BUTTON_DEBOUNCE_MS = 30;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
#if USE_BME280
Adafruit_BME280 environmentSensor;
#else
DHT environmentSensor(DHT_PIN, DHT_TYPE);
#endif

#if ENABLE_TCS34725
Adafruit_TCS34725 colorSensor(
    TCS34725_INTEGRATIONTIME_50MS, TCS34725_GAIN_4X);
#endif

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
int mq137Raw = 0;
int mq135Raw = 0;
#if ENABLE_MQ4
int mq4Raw = 0;
#endif
float temperatureC = NAN;
float humidityPercent = NAN;
#if ENABLE_TCS34725
uint16_t colorRed = 0;
uint16_t colorGreen = 0;
uint16_t colorBlue = 0;
uint16_t colorClear = 0;
#endif
bool environmentSensorReady = false;
#if ENABLE_TCS34725
bool colorSensorReady = false;
#endif
unsigned long lastSensorReadMs = 0;
unsigned long lastSerialPrintMs = 0;

void readSensors() {
  mq137Raw = analogRead(MQ137_PIN);
  mq135Raw = analogRead(MQ135_PIN);
#if ENABLE_MQ4
  mq4Raw = analogRead(MQ4_PIN);
#endif

#if USE_BME280
  if (environmentSensorReady) {
    temperatureC = environmentSensor.readTemperature();
    humidityPercent = environmentSensor.readHumidity();
  } else {
    temperatureC = NAN;
    humidityPercent = NAN;
  }
#else
  temperatureC = environmentSensor.readTemperature();
  humidityPercent = environmentSensor.readHumidity();
#endif

#if ENABLE_TCS34725
  if (colorSensorReady) {
    colorSensor.getRawData(&colorRed, &colorGreen, &colorBlue, &colorClear);
  }
#endif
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
  // Gas sensors are uncalibrated ADC readings, never ppm in this sketch.
  Serial.print(F("\",\"gas_ppm\":null,\"mq137_raw\":"));
  Serial.print(mq137Raw);
  Serial.print(F(",\"mq135_raw\":"));
  Serial.print(mq135Raw);
  Serial.print(F(",\"mq4_raw\":"));
#if ENABLE_MQ4
  Serial.print(mq4Raw);
#else
  Serial.print(F("null"));
#endif
  Serial.print(F(",\"temp_c\":"));
  printMeasurementOrNull(temperatureC);
  Serial.print(F(",\"humidity\":"));
  printMeasurementOrNull(humidityPercent);
  Serial.print(F(",\"color_r\":"));
#if ENABLE_TCS34725
  if (colorSensorReady) Serial.print(colorRed);
  else Serial.print(F("null"));
#else
  Serial.print(F("null"));
#endif
  Serial.print(F(",\"color_g\":"));
#if ENABLE_TCS34725
  if (colorSensorReady) Serial.print(colorGreen);
  else Serial.print(F("null"));
#else
  Serial.print(F("null"));
#endif
  Serial.print(F(",\"color_b\":"));
#if ENABLE_TCS34725
  if (colorSensorReady) Serial.print(colorBlue);
  else Serial.print(F("null"));
#else
  Serial.print(F("null"));
#endif
  Serial.print(F(",\"color_clear\":"));
#if ENABLE_TCS34725
  if (colorSensorReady) Serial.print(colorClear);
  else Serial.print(F("null"));
#else
  Serial.print(F("null"));
#endif
  Serial.print(F(",\"sensor_flag\":\""));

  bool sensorError = isnan(temperatureC) || isnan(humidityPercent) ||
                     isinf(temperatureC) || isinf(humidityPercent);
#if USE_BME280
  sensorError = sensorError || !environmentSensorReady;
#endif
#if ENABLE_TCS34725
  sensorError = sensorError || !colorSensorReady;
#endif
  if (sensorError) Serial.print(F("SENSOR_ERROR"));
  else Serial.print(F("MONITOR_ONLY"));
  Serial.println(F("\"}"));
}

void drawReadingsPage() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("MEAT MONITOR - DEMO"));
  display.println(F("--------------------"));
  display.print(F("Temp: "));
  if (isnan(temperatureC)) display.println(F("sensor error"));
  else {
    display.print(temperatureC, 1);
    display.println(F(" C"));
  }
  display.print(F("Humidity: "));
  if (isnan(humidityPercent)) display.println(F("sensor error"));
  else {
    display.print(humidityPercent, 1);
    display.println(F(" %"));
  }
  display.print(F("MQ-137 NH3 raw: "));
  display.println(mq137Raw);
  display.print(F("MQ-135 VOC raw: "));
  display.println(mq135Raw);
  display.print(F("MQ-4 methane: "));
#if ENABLE_MQ4
  display.println(mq4Raw);
#else
  display.println(F("disabled"));
#endif
}

void drawOptionalSensorsPage() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("OPTIONAL SENSOR"));
  display.println(F("--------------------"));
#if ENABLE_TCS34725
  if (colorSensorReady) {
    display.print(F("Color R: "));
    display.println(colorRed);
    display.print(F("Color G: "));
    display.println(colorGreen);
    display.print(F("Color B: "));
    display.println(colorBlue);
    display.print(F("Clear: "));
    display.println(colorClear);
  } else {
    display.println(F("TCS34725 error"));
  }
#else
  display.println(F("TCS34725 disabled"));
#endif
#if USE_BME280
  display.println(F("Climate: BME280"));
#else
  display.println(F("Climate: DHT22"));
#endif
  display.println(F("Raw values only"));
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
  display.println(F("Follow food-safety"));
  display.println(F("guidance; when unsure,"));
  display.println(F("discard the food."));
}

void drawScreen() {
  display.clearDisplay();
  if (screenPage == 0) drawReadingsPage();
  else if (screenPage == 1) drawOptionalSensorsPage();
  else drawSafetyPage();
  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  pinMode(BUTTON_NEXT_PIN, INPUT_PULLUP);
  pinMode(BUTTON_PREVIOUS_PIN, INPUT_PULLUP);
#if USE_BME280
  environmentSensorReady = environmentSensor.begin(BME280_I2C_ADDRESS);
#else
  environmentSensor.begin();
  environmentSensorReady = true;
#endif
#if ENABLE_TCS34725
  colorSensorReady = colorSensor.begin();
#endif

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println(F("ERROR: OLED initialization failed"));
    while (true) delay(1000);
  }

  readSensors();
  drawScreen();
  printJsonReading();
  lastSensorReadMs = millis();
  lastSerialPrintMs = millis();
}

void loop() {
  const unsigned long now = millis();
  const bool nextPressed = nextButton.wasPressed();
  const bool previousPressed = previousButton.wasPressed();
  bool pageChanged = false;

  if (nextPressed || previousPressed) {
    screenPage = (screenPage + 1) % 3;
    pageChanged = true;
  }

  if (now - lastSensorReadMs >= SENSOR_INTERVAL_MS) {
    lastSensorReadMs = now;
    readSensors();
    pageChanged = true;
  }

  if (pageChanged) drawScreen();

  if (now - lastSerialPrintMs >= SERIAL_INTERVAL_MS) {
    lastSerialPrintMs = now;
    printJsonReading();
  }
}
