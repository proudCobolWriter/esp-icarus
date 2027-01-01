// LIBRARIES
//>Remote control

#include <ESPAsyncWebServer.h>  // install the right library by user "ESP32Async"! Link is the following:
                                // https://github.com/ESP32Async/ESPAsyncWebServer
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <WiFi.h>

//>Sensors

#include "MAX6675.h"  // Rob Tillaart
#include "HX711.h"    // Rob Tillaart
#include "INA226.h"   // Rob Tillaart
#include <LCD_I2C.h>  // Blackhack


#include "Secrets.h"


// MACRO-DEFINED CONSTANTS

// #define PRINT_SENSOR_DATA

// TYPED CONSTANTS

constexpr char     *FILES_DIR = "/serve/";
constexpr char     *INDEX_PATH = "/serve/index.html";

constexpr bool     IGNORE_WIFI_EVENTS = true;  // disable for debugging
constexpr uint16_t WEB_SERVER_EMIT_INTERVAL = 1000; // in ms
constexpr uint16_t WEB_SERVER_PORT = 80;   // default HTTP protocol port
constexpr uint8_t  MAX_RETRIES = 5;

constexpr uint8_t  LCD_SCREEN_REFRESH_RATE = 1;  // how many times a second
constexpr uint8_t  LCD_I2C_ADDR = 0x27;
constexpr uint8_t  LCD_COLUMNS = 16;
constexpr uint8_t  LCD_ROWS = 2;

constexpr uint8_t  SPI_MISO_PIN = 19;  // also labeled SO
constexpr uint8_t  SPI_CLK_PIN = 18;   // also labeled SCK
constexpr uint8_t  SPI_CS_PIN = 5;     // sensor select pin

constexpr uint8_t  LOADCELL_DT_PIN = 17;
constexpr uint8_t  LOADCELL_SCK_PIN = 16;
constexpr float    LOADCELL_CAL_FACTOR = 417.0f;  // value for a 5kg weighing scale, retrieved from the HX711_Load_Bar sketch
constexpr bool     LOADCELL_INVERT_MASS = false;

constexpr uint8_t  BATTERY_CELLS = 3;  // type here the amount of cells IN SERIES (S) of the battery used
constexpr uint8_t  PROPELLER_BLADES_COUNT = 3;  // I put tape on only one blade (EDIT: it now works without tape somewhat reliably, polycarbonate seems to have turned suddenly opaque in the infrared spectrum...)

constexpr uint8_t  INA226_I2C_ADDRESS = 0x40;
constexpr float    INA226_MAX_CURRENT = 8.0f;
constexpr float    INA226_SHUNT_RESISTANCE = 0.01f;

constexpr uint8_t  TCRT_ANALOG_PIN = 33; // on the ESP32, when the WiFi is running ADC2 pins are locked and cannot be used reliably. Prefer ADC1 pins
constexpr int16_t  TCRT_ANALOG_UPPER_THRESHOLD = 3400;
constexpr int16_t  TCRT_ANALOG_LOWER_THRESHOLD = 3200;
constexpr uint16_t TCRT_ZERO_FALLBACK_RPM_INTERVAL = 2000;

constexpr uint16_t BUZZER_DEFAULT_FREQUENCY = 800;
constexpr uint8_t  BUZZER_PWM_RESOLUTION = 8;
constexpr uint8_t  BUZZER_PIN = 23;

constexpr uint16_t ESC_FULL_THROTTLE_PULSE_WIDTH = 2000;  // in microseconds
constexpr uint16_t ESC_IDLE_THROTTLE_PULSE_WIDTH = 1000;  // in microseconds
constexpr uint16_t ESC_FREQUENCY = 50;                    // 20 ms
constexpr uint8_t  ESC_RESOLUTION = 16;
constexpr uint8_t  ESC_PIN = 27;

constexpr uint8_t  LED_RED_PIN = 26;
constexpr uint8_t  LED_GREEN_PIN = 25;

constexpr uint8_t  INTERACT_BUTTON_PIN = 0;  // GPIO0 should correspond to the BOOT button

constexpr uint16_t TEST_BENCH_DISARM_COOLDOWN = 10000;
constexpr uint16_t TEST_BENCH_ARM_DURATION = 5000;
constexpr uint16_t TEST_BENCH_CURRENT_EMERGENCY_CUTOFF = 10; // in amps, over-current guard

// INSTANTIATING

AsyncWebServer server(WEB_SERVER_PORT);
AsyncWebSocket ws("/ws");

HX711 SCALE;
MAX6675 TEMP(SPI_CS_PIN, SPI_MISO_PIN, SPI_CLK_PIN);
LCD_I2C LCD(LCD_I2C_ADDR, LCD_COLUMNS, LCD_ROWS);
INA226 INA(INA226_I2C_ADDRESS);

JsonDocument data;

// CUSTOM CHARS FOR THE LCD1602

uint8_t degree[8] = { 0b00110, 0b01001, 0b01001, 0b00110, 0, 0, 0, 0 };

// TASK HANDLES

TaskHandle_t MAX6675TaskHandle = NULL;
TaskHandle_t HX711TaskHandle = NULL;
TaskHandle_t INA226TaskHandle = NULL;
TaskHandle_t TCRT5000TaskHandle = NULL;
TaskHandle_t EMIT_DATA_TaskHandle = NULL;
TaskHandle_t LoopHandle = NULL;

// STATES

bool hasLastPass = false;
bool propellerDetected = false;

uint32_t recordingStartMillis = 0;
uint32_t lastPropFlyoverTimestamp = 0;
uint32_t lastThrottleChangeTimestamp = 0;

float targetRpm = 0.0f;

bool isReady = false;
bool shouldRunProgram = false;

bool armed = false;
bool arming = false;

float throttleCommand = 0.0f;
float lastThrottleCommand = 0.0f;

volatile float rpm = 0.0f;
volatile float temp = 0.0f;
volatile float mass = 0.0f;
volatile float power = 0.0f;
volatile float voltage = 0.0f;
volatile float current = 0.0f;
volatile float efficiency = 0.0f;
volatile float cellVoltage = 0.0f;

// TEST BENCH

uint16_t usToDuty(uint16_t pulseWidth) {
  const uint32_t period_us = 1000000 / ESC_FREQUENCY;
  const uint32_t duty = (65536u * pulseWidth + period_us / 2u) / period_us;

  if (duty > 65535u) return 65535u;
  return static_cast<uint16_t>(duty);
}

constexpr uint16_t kEscSpanUs = ESC_FULL_THROTTLE_PULSE_WIDTH - ESC_IDLE_THROTTLE_PULSE_WIDTH;

void commandPulseUs(uint16_t us) {
  ledcWrite(ESC_PIN, usToDuty(us));
}

void commandThrust(float throttle) {
  if (throttle < 0.0f) throttle = 0.0f;
  if (throttle > 100.0f) throttle = 100.0f;

  if (lastThrottleCommand != throttle) {
    lastThrottleChangeTimestamp = millis();
  }

  throttleCommand = throttle;
  lastThrottleCommand = throttleCommand;

  float us_exact = ESC_IDLE_THROTTLE_PULSE_WIDTH + (throttle / 100.0f) * kEscSpanUs;
  commandPulseUs(static_cast<uint16_t>(us_exact + 0.5f));
}

void commandThrust(uint16_t us) {
  if (us < ESC_IDLE_THROTTLE_PULSE_WIDTH) us = ESC_IDLE_THROTTLE_PULSE_WIDTH;
  if (us > ESC_FULL_THROTTLE_PULSE_WIDTH) us = ESC_FULL_THROTTLE_PULSE_WIDTH;

  float throttle = (kEscSpanUs > 0u) ? (static_cast<float>(us - ESC_IDLE_THROTTLE_PULSE_WIDTH) / kEscSpanUs) * 100.0f : 0.0f;

  if (lastThrottleCommand != throttle) {
    lastThrottleChangeTimestamp = millis();
  }

  throttleCommand = throttle;
  lastThrottleCommand = throttleCommand;

  commandPulseUs(us);
}

void getNetworkInfo() {
  // comes from the sketch CLEAN_WEB_SERVER_Demo

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("[*] Network information for "));
    Serial.println(SECRET_SSID);

    Serial.println("[+] BSSID : " + WiFi.BSSIDstr());
    Serial.print(F("[+] Gateway IP : "));
    Serial.println(WiFi.gatewayIP().toString());
    Serial.print(F("[+] Subnet Mask : "));
    Serial.println(WiFi.subnetMask().toString());
    Serial.println((String) "[+] RSSI : " + WiFi.RSSI() + " dB");
    Serial.print(F("[+] ESP32 IP : "));
    Serial.println(WiFi.localIP().toString());
  }
}

void WiFiEventHandler(WiFiEvent_t event) {
  // comes from the sketch CLEAN_WEB_SERVER_Demo

  Serial.printf("Got Event: %d\n", event);
}

void updateDataDocument() {
  JsonObject telemetry = data["telemetry"].to<JsonObject>();

  telemetry["timestamp"] = millis() - recordingStartMillis;
  telemetry["throttle"] = throttleCommand;

  telemetry["rpm"] = rpm;
  telemetry["temp"] = temp;
  telemetry["mass"] = mass;
  telemetry["power"] = power;
  telemetry["voltage"] = voltage;
  telemetry["current"] = current;
  telemetry["efficiency"] = efficiency;
  telemetry["cellVoltage"] = cellVoltage;
  
  JsonObject pwm = data["telemetry"]["pwm"].to<JsonObject>();

  pwm["idle"] = ESC_IDLE_THROTTLE_PULSE_WIDTH;
  pwm["full"] = ESC_FULL_THROTTLE_PULSE_WIDTH;
  pwm["frequency"] = ESC_FREQUENCY;
}

void initWiFi() {
  // comes from the sketch CLEAN_WEB_SERVER_Demo

  esp_log_level_set("wifi", ESP_LOG_NONE);

  uint8_t retryCount = 0;

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  // Don't save the WiFi settings to flash memory (NVS)

  Serial.println(F("*********************************************************"));

  if (!IGNORE_WIFI_EVENTS)
    WiFi.onEvent(WiFiEventHandler);

  while (WiFi.status() != WL_CONNECTED && retryCount < MAX_RETRIES) {
    retryCount++;
    Serial.printf("[+] Connecting to %s (Attempt %d/%d)...", SECRET_SSID, retryCount, MAX_RETRIES);

    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print(F("Connecting to"));
    LCD.setCursor(0, 1);
    LCD.print(F("WiFi... "));

    char ssidLine[9] = {};
    snprintf(ssidLine, sizeof(ssidLine), "%s", SECRET_SSID);

    LCD.print(ssidLine);

    WiFi.disconnect(true);
    delay(100);

    WiFi.begin(SECRET_SSID, SECRET_WPA_PASS);

    uint8_t timeoutCounter = 0;
    while (WiFi.status() != WL_CONNECTED && timeoutCounter < 20) {
      delay(250);
      Serial.print(".");
      timeoutCounter++;
    }
    Serial.println("");

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println(F("[-] Association failed or timed out. Backing off..."));
      delay(retryCount * 2000);

      LCD.clear();
      LCD.setCursor(0, 0);
      LCD.print(F("Association FAIL"));
      LCD.setCursor(0, 1);
      LCD.print(F("Backing off..."));
    }
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("[-] CRITICAL: WiFi connection failed completely. Sleeping..."));

    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print(F("CRITICAL FAILURE"));
    LCD.setCursor(0, 1);
    LCD.print(F("Sleeping..."));

    while (true)
      delay(500);
  }

  Serial.println(F("[+] Successfully connected to the WiFi network!"));
  Serial.println(F("*********************************************************"));

  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print(F("SUCCESS!"));

  int8_t rssi = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : -99;  // -128 to 127 expected
  char rssiLine[17] = {};
  snprintf(rssiLine, sizeof(rssiLine), "RSSI: %ddBm", rssi);

  LCD.setCursor(0, 1);
  LCD.print(rssiLine);

  getNetworkInfo();

  delay(1500);
}

void initWebServer() {
  server.begin();
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (LittleFS.exists(INDEX_PATH)) {
      AsyncWebServerResponse *response = request->beginResponse(LittleFS, INDEX_PATH, "text/html");

      if (response != nullptr) {
        // uncomment the following if the actual files are gzipped (which you may agree is useful on MCUs like the ESP32)
				// response->addHeader("Content-Encoding", "gzip");
				response->addHeader("Content-Type", "text/html");
				response->addHeader("Cache-Control", "no-cache");
				request->send(response);
				return;
      } else {
        Serial.println(F("Null pointer exception whilst handling client dashboard GET request"));
      }
    }

    request->send(500, "text/plain", F("Internal Error: index file missing from LittleFS"));

		Serial.println(F("Internal Error: index file missing from LittleFS"));
  });

  AsyncStaticWebHandler &handler = server.serveStatic("/", LittleFS, FILES_DIR);
  handler.setCacheControl("no-store");

  server.onNotFound([](AsyncWebServerRequest *request) {
    if (request->method() == HTTP_OPTIONS) {
      AsyncWebServerResponse *response = request->beginResponse(200);
      response->addHeader("Access-Control-Allow-Origin", "*");
      response->addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
      response->addHeader("Access-Control-Allow-Headers", "Content-Type");
      response->addHeader("Access-Control-Max-Age", "7200");
      request->send(response);
      return;
    }

    request->send(404, "text/plain", "Page Not Found");
  });
}

void onWSEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  uint32_t clientId = client->id();

  switch (type) {
    case WS_EVT_CONNECT:
      Serial.println("Client connected.");

      if (arming) {
        client->text(F("ARMING-STATE:ARMING"));
      } else if (armed) {
        client->text(F("ARMING-STATE:ARMED"));
      } else {
        client->text(F("ARMING-STATE:DISARMED"));
      }

      if (shouldRunProgram) {
        client->text("PROGRAM-STATUS:STARTING");
      } else {
        client->text("PROGRAM-STATUS:ENDING");
      }
      
      break;
    case WS_EVT_DISCONNECT:
      Serial.println("Client disconnected.");

      break;
    case WS_EVT_DATA: {
      if (!isReady) break;

      AwsFrameInfo *info = (AwsFrameInfo *)arg;
      if (info->opcode == WS_TEXT) {
        data[len] = 0;

        if (info->final && info->index == 0 && info->len == len) {
          String message((char *)data, len);

          if (message.startsWith("SET-THROTTLE:")) {
            String payload = message.substring(13);

            const float rcvd_command = payload.toFloat();

            if (shouldRunProgram && rcvd_command == 0.0f) {
              shouldRunProgram = false;
              
              commandThrust(0.0f);
              Serial.println("Program aborting...");

              break;
            } else if (shouldRunProgram && rcvd_command != 0.0f) {
              Serial.println("Cannot interfer with the program's own throttle control!");
              break;
            }

            if (rcvd_command < 0.0f) {
              commandThrust(0.0f);

              Serial.println("Received out of bound throttle command, setting throttle to IDLE");
            } else if (rcvd_command > 100.0f) {
              if (lastThrottleCommand != 100.0f) {
                lastThrottleChangeTimestamp = millis();
              }

              lastThrottleCommand = throttleCommand;
              throttleCommand = 100.0f;

              Serial.println("Received out of bound throttle command, setting throttle to FULL");
            } else {
              if (rcvd_command == 0.0f) {
                commandThrust(0.0f);
              } else {
                if (lastThrottleCommand != rcvd_command) {
                  lastThrottleChangeTimestamp = millis();
                }

                lastThrottleCommand = throttleCommand;
                throttleCommand = rcvd_command;
              }

              commandThrust(rcvd_command);

              Serial.printf("Received nominal throttle command, setting throttle to %.2f%%\n", rcvd_command);
            }
          } else if (message.startsWith("SET-PROGRAM:")) {
            String payload = message.substring(12);

            bool isOn = payload == "ON";
            bool isOff = payload == "OFF";

            if (isOn == isOff) break;

            if (isOn == shouldRunProgram) {
              Serial.printf("The program is already %s...\n", isOn ? "ON" : "OFF");
              break;
            }

            shouldRunProgram = isOn;

            if (isOff) commandThrust(0.0f);
          }
        }
      }

      break;
    }
    default:
      break;
  }
}

void initWebSocket() {
  ws.textAll(F("ONLINE"));
  ws.onEvent(onWSEvent);
  server.addHandler(&ws);
}

void initLCD() {
  LCD.begin();

  Wire.beginTransmission(LCD_I2C_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.println(F("LCD screen unavailable"));
    return;
  };

  Serial.println(F("LCD screen available"));

  LCD.backlight();
  LCD.noAutoscroll();
  LCD.createChar(0, degree);

  LCD.setCursor(0, 0);
  LCD.print(F(">TEST BENCH INIT"));
  LCD.setCursor(0, 1);
  LCD.print(F("    WELCOME!    "));

  delay(1500);
}

void initMAX6675() {
  SPI.begin();

  TEMP.begin();

  TEMP.setSPIspeed(4000000);
  TEMP.setOffset(0);

  int status = TEMP.read();
  if (status != 0) {
    Serial.println(F("MAX6675 unavailable"));
    return;
  }

  Serial.println(F("MAX6675 available"));

  temp = TEMP.getCelsius();

  xTaskCreatePinnedToCore(MAX6675Task, "MAX6675Task", 4096, NULL, 0, &MAX6675TaskHandle, tskNO_AFFINITY);
}

void initHX711() {
  SCALE.begin(LOADCELL_DT_PIN, LOADCELL_SCK_PIN);
  SCALE.set_medavg_mode();
  SCALE.set_scale(LOADCELL_CAL_FACTOR);
  SCALE.tare(10);  // gets rid of the initial enormous offset

  bool ready = SCALE.wait_ready_timeout();
  if (!ready) {
    Serial.println(F("HX711 unavailable"));
    return;
  }

  Serial.println(F("HX711 available"));

  mass = SCALE.get_units();
  if (LOADCELL_INVERT_MASS) mass *= -1;

  xTaskCreatePinnedToCore(HX711Task, "HX711Task", 4096, NULL, 0, &HX711TaskHandle, tskNO_AFFINITY);
}

void initINA226() {
  // Wire.begin(); already called in initLCD()

  if (!INA.begin()) {
    Serial.println(F("INA226 unavailable"));
    return;
  }

  Serial.println(F("INA226 available"));

  int err = INA.setMaxCurrentShunt(INA226_MAX_CURRENT, INA226_SHUNT_RESISTANCE);
  if (err != 0) {
    Serial.print(F("Calibration error for the INA226: "));
    Serial.println(err);
    return;
  }

  INA.setAverage(INA226_64_SAMPLES);

  INA.setBusVoltageConversionTime(INA226_1100_us);
  INA.setShuntVoltageConversionTime(INA226_1100_us);

  voltage = INA.getBusVoltage();
  current = INA.getCurrent();
  power = voltage * current;
  cellVoltage = voltage / BATTERY_CELLS;

  xTaskCreatePinnedToCore(INA226Task, "INA226Task", 4096, NULL, 0, &INA226TaskHandle, tskNO_AFFINITY);
}

void initTCRT5000() {
  xTaskCreatePinnedToCore(TCRT5000Task, "TCRT5000Task", 4096, NULL, 0, &TCRT5000TaskHandle, tskNO_AFFINITY);
}

void initBuzzer() {
  ledcAttach(BUZZER_PIN, BUZZER_DEFAULT_FREQUENCY, BUZZER_PWM_RESOLUTION);
  ledcWrite(BUZZER_PIN, 0);

  // ledcChangeFrequency example:
  // ledcChangeFrequency(BUZZER_PIN, frequency, PWM_RESOLUTION);
}

void initLEDs() {
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);

  digitalWrite(LED_RED_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, HIGH);
}

void initESC() {
  ledcAttach(ESC_PIN, ESC_FREQUENCY, ESC_RESOLUTION);
  commandThrust(0.0f);
}

void initButton() {
  pinMode(INTERACT_BUTTON_PIN, INPUT_PULLUP);
}

void toggleLED(bool red = true) {
  digitalWrite(LED_RED_PIN, red ? HIGH : LOW);
  digitalWrite(LED_GREEN_PIN, red ? LOW : HIGH);
}

void beep(uint16_t duration = 500) {
  ledcWrite(BUZZER_PIN, 128);
  delay(duration);
  ledcWrite(BUZZER_PIN, 0);
}

void flickerLED(uint8_t flickers = 10, uint16_t interval = 100) {
  for (int i = 0; i < flickers; i++) {
    delay(interval);
    toggleLED(true);
    delay(interval);
    toggleLED(false);
  }
}

void initSensors() {
  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print(F("  SENSORS INIT  "));
  LCD.setCursor(0, 1);
  LCD.print(F(" PLEASE WAIT... "));

  initMAX6675();
  initHX711();
  initINA226();
  initTCRT5000();
  initBuzzer();
  initLEDs();
  initESC();
  initButton();

  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print(F(" SENSORS READY! "));

  xTaskCreatePinnedToCore(EMIT_DATA_Task, "EMIT_DATA_Task", 4096, NULL, 0, &EMIT_DATA_TaskHandle, tskNO_AFFINITY);

  delay(1000);
}

void MAX6675Task(void *parameter) {
  for (;;) {
    int status = TEMP.read();
    if (status != 0) {
      Serial.println(F("MAX6675 link severed..."));
      break;
    }

    float currentValue = TEMP.getCelsius();

    temp += 0.6 * (currentValue - temp);

    #ifdef PRINT_SENSOR_DATA
    Serial.printf("temp:%.2f\n", temp);
    #endif

    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

void HX711Task(void *parameter) {
  for (;;) {
    bool ready = SCALE.wait_ready_timeout();
    if (!ready) {
      Serial.println(F("HX711 link severed..."));
      break;
    }

    float currentValue = SCALE.get_units();
    if (LOADCELL_INVERT_MASS) currentValue *= -1;

    mass += 0.3 * (currentValue - mass);
    efficiency = (power != 0) ? mass / power : 0;

    #ifdef PRINT_SENSOR_DATA
    Serial.printf("mass:%.2f\n", mass);
    #endif

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void INA226Task(void *parameter) {
  for (;;) {
    if (!INA.waitConversionReady(1000)) {
      Wire.end();
      Wire.begin();
      Serial.println("INA226 link severed...");
      return;
    }

    float currentVoltageValue = INA.getBusVoltage();
    float currentCurrentValue = INA.getCurrent();

    int err = INA.getLastError();
    if (err != 0) {
      Serial.printf("INA226 error detected: %d\n", err);
      Serial.println(F("INA226 link severed..."));
      return;
    }

    voltage += 0.4 * (currentVoltageValue - voltage);
    current += 0.4 * (currentCurrentValue - current);
    power = voltage * current;
    cellVoltage = voltage / BATTERY_CELLS;

    if (currentCurrentValue >= TEST_BENCH_CURRENT_EMERGENCY_CUTOFF) {
      Serial.println("ABORTING... OVER-CURRENT DETECTED!");

      if (MAX6675TaskHandle != NULL) vTaskDelete(MAX6675TaskHandle);
      if (HX711TaskHandle != NULL) vTaskDelete(HX711TaskHandle);
      if (TCRT5000TaskHandle != NULL) vTaskDelete(TCRT5000TaskHandle);
      if (EMIT_DATA_TaskHandle != NULL) vTaskDelete(EMIT_DATA_TaskHandle);
      if (LoopHandle != NULL) vTaskDelete(LoopHandle);

      ledcWrite(ESC_PIN, 0);
      Serial.println(ledcDetach(ESC_PIN));

      LCD.clear();
      LCD.setCursor(0, 0);
      LCD.print(F(" EMERGENCY STOP "));
      LCD.setCursor(0, 1);
      LCD.print(F("  OVER-CURRENT  "));

      ws.closeAll();
      server.end();
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);

      vTaskDelete(NULL);
      return;
    }

    #ifdef PRINT_SENSOR_DATA
    Serial.printf("voltage:%.2f\n", voltage);
    Serial.printf("current:%.2f\n", current);
    Serial.printf("power:%.2f\n", power);
    Serial.printf("cell_voltage:%.2f\n", cellVoltage);
    #endif
    
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void TCRT5000Task(void *parameter) {
  for (;;) {
    int16_t analogValue = analogRead(TCRT_ANALOG_PIN);  // by default, the ESP32's ADC resolution is 12 bits, so expect values between 0 and 4095.
    uint32_t now = millis();

    if (propellerDetected && analogValue > TCRT_ANALOG_UPPER_THRESHOLD) propellerDetected = false;
    if (!propellerDetected && analogValue < TCRT_ANALOG_LOWER_THRESHOLD) {
      propellerDetected = true;

      if (hasLastPass) {
        uint32_t delta = now - lastPropFlyoverTimestamp;
        if (delta > 0) {
          targetRpm = (1000.0f / delta) / PROPELLER_BLADES_COUNT * 60.0f;
        }
      } else {
        hasLastPass = true;
      }

      lastPropFlyoverTimestamp = now;
    }

    if (now - lastPropFlyoverTimestamp > TCRT_ZERO_FALLBACK_RPM_INTERVAL && targetRpm != 0.0f) {
      targetRpm = 0.0f;
      hasLastPass = false;
      propellerDetected = false;
      lastPropFlyoverTimestamp = 0;
    }

    rpm += 0.01f * (targetRpm - rpm); // roughly tau equals to 100ms

    if (rpm < 0.01f) rpm = 0.0f;

    #ifdef PRINT_SENSOR_DATA
    Serial.printf("rpm:%.2f\n", rpm);
    Serial.printf("analog_raw:%d\n", analogValue);
    #endif

    vTaskDelay(pdMS_TO_TICKS(1));
  }
}

void EMIT_DATA_Task(void *parameter) {
  for (;;) {
    emitData();
    vTaskDelay(pdMS_TO_TICKS(WEB_SERVER_EMIT_INTERVAL));
  }
}

bool waitButtonPressAndRelease(uint8_t pin, uint32_t timeoutMs = 0) {
  uint32_t start = millis();

  while (timeoutMs == 0 || (millis() - start) < timeoutMs) {
    if (digitalRead(pin) == LOW) {
      delay(25);  // debounce

      if (digitalRead(pin) == LOW) {                // simple check to see if it's noise
        while (digitalRead(pin) == LOW) delay(10);  // waits till release
        return true;
      }
    }

    delay(10);
  }

  return false;
}

void promptCalibrate() {
  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print(F("Press the button"));
  LCD.setCursor(0, 1);
  LCD.print(F("5 to CALIBRATE 5"));

  beep();

  bool calibrate = false;
  int8_t lastShown = -1;
  uint32_t end = millis() + 5000;

  while (true) {
    uint32_t now = millis();
    int32_t delta = end - now;
    if (delta <= 0) break;

    if (digitalRead(INTERACT_BUTTON_PIN) == LOW) {
      delay(25);                                      // debounce
      if (digitalRead(INTERACT_BUTTON_PIN) == LOW) {  // simple check to see if it's noise
        while (digitalRead(INTERACT_BUTTON_PIN) == LOW) delay(10);
        calibrate = true;
        break;
      }
    }

    int8_t secondsLeft = delta / 1000;
    if (secondsLeft != lastShown) {
      lastShown = secondsLeft;
      LCD.setCursor(0, 1);
      LCD.print(secondsLeft);
      LCD.setCursor(15, 1);
      LCD.print(secondsLeft);
    }

    delay(10);
  }

  if (calibrate) {
    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print(F("CALIBRATE START!"));
    LCD.setCursor(0, 1);
    LCD.print(F(">UNPLUG THE LIPO"));

    beep();

    delay(5000);

    commandThrust(100.0f);

    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print(F(" PWM SET TO MAX "));
    LCD.setCursor(0, 1);
    LCD.print(F(">PLUG THE LIPO"));

    beep();

    delay(5000);

    commandThrust(0.0f);

    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print(F(" PWM SET TO MIN "));
    LCD.setCursor(0, 1);
    LCD.print(F("WAIT FOR 3 BEEPS"));

    beep();

    delay(5000);

    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print(F("CALIBRATION"));
    LCD.setCursor(0, 1);
    LCD.print(F("COMPLETED!"));

    beep();

    delay(2000);

    runup();
  }
}

void runup() {
  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print(F("BLDC MOTOR RUNUP"));
  LCD.setCursor(0, 1);
  LCD.print(F("Put off the prop"));

  delay(2000);

  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print(F("Press the button"));
  LCD.setCursor(0, 1);
  LCD.print(F("   Once ready   "));

  waitButtonPressAndRelease(INTERACT_BUTTON_PIN);

  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print(F("Current throttle"));
  LCD.setCursor(0, 1);
  LCD.print(F("T: 0.0%"));

  beep();
  delay(500);

  ledcWrite(BUZZER_PIN, 128);
  flickerLED();
  toggleLED(true);  // red
  ledcWrite(BUZZER_PIN, 0);

  for (uint16_t i = ESC_IDLE_THROTTLE_PULSE_WIDTH; i <= ESC_FULL_THROTTLE_PULSE_WIDTH; i += 100) {
    uint16_t span = ESC_FULL_THROTTLE_PULSE_WIDTH - ESC_IDLE_THROTTLE_PULSE_WIDTH;
    float percent = (span > 0) ? (float)(i - ESC_IDLE_THROTTLE_PULSE_WIDTH) / span * 100.0f : 0.0f;

    commandThrust(i);

    Serial.printf("Throttle set to %.1f%%\n", percent);

    char line[17] = {};
    snprintf(line, sizeof(line), "T: %.1f%%", percent);

    LCD.setCursor(0, 1);
    LCD.print(F("                "));
    LCD.setCursor(0, 1);
    LCD.print(line);

    delay(1000);
  }

  commandThrust(0.0f);
  toggleLED(false);  // green
  beep();

  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print(F("     RUN-UP     "));
  LCD.setCursor(0, 1);
  LCD.print(F("   COMPLETED!   "));

  delay(2000);

  LCD.clear();
}

void runProgram() {
  ws.textAll(F("PROGRAM-STATUS:STARTING"));

  constexpr uint32_t RAMPUP_PHASE_DURATION_MS = 60000;
  constexpr uint32_t DELAY_MS = 100;

  for (float throttle = 0.0f; throttle <= 100.0f && shouldRunProgram; throttle += 100.0f / (RAMPUP_PHASE_DURATION_MS / DELAY_MS)) {
    commandThrust(throttle);
    delay(DELAY_MS);
  }

  commandThrust(0.0f);

  shouldRunProgram = false;
  ws.textAll(F("PROGRAM-STATUS:ENDING"));
}

String stringifyDocument(const JsonDocument &doc) {
	String jsonOutput;
	jsonOutput.reserve(measureJson(doc) + 1);
	serializeJson(doc, jsonOutput);
	return jsonOutput;
}

void emitData() {
  if (recordingStartMillis == 0) return;

  updateDataDocument();

  ws.cleanupClients();
  ws.textAll("DATA:" + stringifyDocument(data));
}

void mountFS() {
  if (!LittleFS.begin(true)) {
		Serial.println(F("Failure while mounting LittleFS."));
		return;
	}

	Serial.println(F("LittleFS mounted successfully!"));
}

void setupReady() {
  isReady = true;
  recordingStartMillis = millis();

  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print(F("   TEST BENCH   "));
  LCD.setCursor(0, 1);
  LCD.print(F("     READY!     "));

  Serial.println("Test bench is ready!");

  delay(2000);

  LCD.clear();
}

void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;

  mountFS();

  // Startup sequence
  initLCD();
  initWiFi();
  initWebServer();
  initWebSocket();
  initSensors();
  promptCalibrate();
  updateDataDocument();
  setupReady();

  LoopHandle = xTaskGetHandle("loopTask");
}

void loop() {
  const bool nonIdleCommand = throttleCommand != 0.0f || shouldRunProgram;
  const uint32_t timeSinceLastCommand = millis() - lastThrottleChangeTimestamp;

  if (!armed && nonIdleCommand) {
    arming = true;

    ws.textAll(F("ARMING-STATE:ARMING"));

    toggleLED(true);
    beep();

    delay(500);

    ledcWrite(BUZZER_PIN, 128);
    flickerLED(TEST_BENCH_ARM_DURATION / 100 / 2, 100);
    ledcWrite(BUZZER_PIN, 0);
    toggleLED(true);

    armed = true;
    arming = false;

    ws.textAll(F("ARMING-STATE:ARMED"));
  } else if (armed && timeSinceLastCommand > TEST_BENCH_DISARM_COOLDOWN && !nonIdleCommand) {
    armed = false;

    ws.textAll(F("ARMING-STATE:DISARMED"));

    toggleLED(false);
    beep();

    delay(500);
  }

  if (armed) {
    if (shouldRunProgram) {
      runProgram();
    } else {
      commandThrust(throttleCommand);
    }
  }

  delay(100);
}
