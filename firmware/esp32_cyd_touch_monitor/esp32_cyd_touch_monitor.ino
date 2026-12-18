#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <Adafruit_ADS1X15.h>
#include <DHT.h>
#include "config.h"

// Common CYD ESP32-2432S028R pins; verify the exact board revision.
#define I2C_SDA_PIN 22
#define I2C_SCL_PIN 27
#define TOUCH_CS_PIN 33
#define TOUCH_IRQ_PIN 36
#define DHT_PIN 32
#define DHT_TYPE DHT22

// Touch raw ranges vary between CYD batches. Calibrate for your panel.
#define TOUCH_X_MIN 200
#define TOUCH_X_MAX 3900
#define TOUCH_Y_MIN 200
#define TOUCH_Y_MAX 3900

const uint32_t SENSOR_INTERVAL_MS = 2000;
const uint32_t TOUCH_DEBOUNCE_MS = 250;

enum UiScreen { HOME_SCREEN, MESSAGE_SCREEN, RESULT_SCREEN };
UiScreen currentScreen = HOME_SCREEN;

TFT_eSPI tft;
XPT2046_Touchscreen touch(TOUCH_CS_PIN, TOUCH_IRQ_PIN);
Adafruit_ADS1115 ads;
DHT dht(DHT_PIN, DHT_TYPE);

const char* const MEAT_TYPES[] = {"Chicken", "Beef", "Pork", "Fish"};
const char* const PROVIDERS[] = {"gemini", "openai", "claude"};
const uint8_t PROVIDER_COUNT = sizeof(PROVIDERS) / sizeof(PROVIDERS[0]);

uint8_t selectedMeat = 0;
uint8_t selectedProvider = 0;
int16_t mq137Raw = 0;
int16_t mq135Raw = 0;
int16_t mq4Raw = 0;
float temperatureC = NAN;
float humidityPercent = NAN;
bool adsReady = false;
uint32_t lastSensorReadMs = 0;
uint32_t lastTouchMs = 0;
String resultReason;
String resultTip;

void drawButton(int x, int y, int w, int h, const String& label, bool selected) {
  uint16_t fill = selected ? TFT_DARKGREEN : TFT_DARKGREY;
  tft.fillRoundRect(x, y, w, h, 7, fill);
  tft.drawRoundRect(x, y, w, h, 7, TFT_WHITE);
  tft.setTextColor(TFT_WHITE, fill);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(label, x + w / 2, y + h / 2, 2);
}

void drawHome() {
  currentScreen = HOME_SCREEN;
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.drawString("MEAT MONITOR - DEMO", 10, 8, 2);
  tft.drawString("Choose meat type:", 10, 33, 2);
  drawButton(10, 58, 145, 42, "Chicken", selectedMeat == 0);
  drawButton(165, 58, 145, 42, "Beef", selectedMeat == 1);
  drawButton(10, 108, 145, 42, "Pork", selectedMeat == 2);
  drawButton(165, 108, 145, 42, "Fish", selectedMeat == 3);
  drawButton(10, 160, 300, 30, String("AI: ") + PROVIDERS[selectedProvider] + " (tap to change", false);
  drawButton(10, 198, 300, 35, "ANALYZE SENSOR DATA", false);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.drawString("Prototype only - not a food safety test", 10, 238, 1);
}

void drawMessage(const String& title, const String& body, uint16_t color) {
  currentScreen = MESSAGE_SCREEN;
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(color, TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.drawString(title, 10, 12, 2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextWrap(true, true);
  tft.drawString(body, 10, 48, 2);
  tft.setTextWrap(false, false);
  drawButton(10, 190, 300, 40, "BACK", false);
}

bool readTouchPoint(int& x, int& y) {
  if (!touch.touched()) return false;
  TS_Point point = touch.getPoint();
  x = map(point.y, TOUCH_Y_MIN, TOUCH_Y_MAX, 0, tft.width());
  y = map(point.x, TOUCH_X_MIN, TOUCH_X_MAX, 0, tft.height());
  x = constrain(x, 0, tft.width() - 1);
  y = constrain(y, 0, tft.height() - 1);
  return true;
}

void readSensors() {
  if (adsReady) {
    mq137Raw = ads.readADC_SingleEnded(0);
    mq135Raw = ads.readADC_SingleEnded(1);
    mq4Raw = ads.readADC_SingleEnded(2);
  }
  temperatureC = dht.readTemperature();
  humidityPercent = dht.readHumidity();
}

void showAnalysis() {
  if (WiFi.status() != WL_CONNECTED) {
    drawMessage("Wi-Fi unavailable", "Connect the device to Wi-Fi, then try again.", TFT_RED);
    return;
  }
  if (!adsReady) {
    drawMessage("ADC unavailable", "ADS1115 was not detected at I2C address 0x48.", TFT_RED);
    return;
  }
  if (strlen(ANALYSIS_API_URL) == 0 || strlen(API_ROOT_CA_CERT) == 0 || strlen(DEMO_TOKEN) == 0) {
    drawMessage("Configuration needed", "Set the backend URL, demo token, and trusted TLS CA in config.h.", TFT_RED);
    return;
  }

  drawMessage("Analyzing...", "Sending selected meat and sensor readings to the AI backend.", TFT_CYAN);
  WiFiClientSecure client;
  client.setCACert(API_ROOT_CA_CERT);
  HTTPClient http;
  http.setTimeout(25000);
  if (!http.begin(client, ANALYSIS_API_URL)) {
    drawMessage("Connection error", "Could not start HTTPS request to the analysis backend.", TFT_RED);
    return;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + DEMO_TOKEN);
  JsonDocument request;
  request["provider"] = PROVIDERS[selectedProvider];
  request["meat"] = MEAT_TYPES[selectedMeat];
  JsonObject sensors = request["sensors"].to<JsonObject>();
  sensors["mq137_raw"] = mq137Raw;
  sensors["mq135_raw"] = mq135Raw;
  sensors["mq4_raw"] = mq4Raw;
  sensors["gas_ppm"] = nullptr;
  if (isnan(temperatureC) || isinf(temperatureC)) sensors["temp_c"] = nullptr;
  else sensors["temp_c"] = temperatureC;
  if (isnan(humidityPercent) || isinf(humidityPercent)) sensors["humidity"] = nullptr;
  else sensors["humidity"] = humidityPercent;
  sensors["sensor_flag"] = "MONITOR_ONLY";

  String body;
  serializeJson(request, body);
  int status = http.POST(body);
  String responseBody = http.getString();
  http.end();

  if (status < 200 || status >= 300) {
    drawMessage("API request failed", String("Backend HTTP status: ") + status, TFT_RED);
    return;
  }

  JsonDocument response;
  DeserializationError error = deserializeJson(response, responseBody);
  if (error || !response["verdict"].is<const char*>() ||
      !response["scientific_reason"].is<const char*>() ||
      !response["zero_waste_tip"].is<const char*>()) {
    drawMessage("Invalid response", "Backend did not return the required analysis JSON fields.", TFT_RED);
    return;
  }

  resultReason = response["scientific_reason"].as<String>();
  resultTip = response["zero_waste_tip"].as<String>();
  currentScreen = RESULT_SCREEN;
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString(String(MEAT_TYPES[selectedMeat]) + " / " + PROVIDERS[selectedProvider], 10, 8, 2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("MONITOR ONLY", 10, 38, 4);
  tft.setTextWrap(true, true);
  tft.drawString(String("Why: ") + resultReason.substring(0, 100), 10, 88, 2);
  tft.drawString(String("Tip: ") + resultTip.substring(0, 100), 10, 142, 2);
  tft.setTextWrap(false, false);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString("Not a food-safety decision", 10, 184, 1);
  drawButton(10, 200, 300, 32, "BACK", false);
}

void handleTouch() {
  int x, y;
  if (!readTouchPoint(x, y) || millis() - lastTouchMs < TOUCH_DEBOUNCE_MS) return;
  lastTouchMs = millis();

  if (currentScreen != HOME_SCREEN) {
    if (y >= 188 && x <= 310) drawHome();
    return;
  }
  if (y >= 58 && y <= 100) {
    selectedMeat = (x < 160) ? 0 : 1;
    drawHome();
  } else if (y >= 108 && y <= 150) {
    selectedMeat = (x < 160) ? 2 : 3;
    drawHome();
  } else if (y >= 160 && y <= 192 && x <= 310) {
    selectedProvider = (selectedProvider + 1) % PROVIDER_COUNT;
    drawHome();
  } else if (y >= 198 && y <= 236 && x <= 310) {
    readSensors();
    showAnalysis();
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  tft.init();
  tft.setRotation(1);
  touch.begin();
  touch.setRotation(1);

  adsReady = ads.begin(0x48);
  if (adsReady) ads.setGain(GAIN_ONE); // ADS range is not permission to exceed its supply voltage.
  dht.begin();
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  drawMessage("Starting...", "Connecting to Wi-Fi and initializing sensors.", TFT_CYAN);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) delay(250);
  readSensors();
  drawHome();
  lastSensorReadMs = millis();
}

void loop() {
  handleTouch();
  if (millis() - lastSensorReadMs >= SENSOR_INTERVAL_MS) {
    readSensors();
    lastSensorReadMs = millis();
  }
  delay(10);
}
