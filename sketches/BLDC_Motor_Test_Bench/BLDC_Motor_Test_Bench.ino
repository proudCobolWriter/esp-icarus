// LIBRARIES
//>Remote control

#include <ESPAsyncWebServer.h>  // install the right library by user "ESP32Async"! Link is the following:
                                // https://github.com/ESP32Async/ESPAsyncWebServer
#include <WiFi.h>

//>Sensors

#include "MAX6675.h" // Rob Tillaart
#include "HX711.h"   // Rob Tillaart
#include "INA226.h"  // Rob Tillaart
#include <LCD_I2C.h> // Blackhack


#include "Secrets.h"


// TYPED CONSTANTS

constexpr bool     IGNORE_WIFI_EVENTS = true;
constexpr uint16_t WEB_SERVER_PORT = 80;
constexpr uint8_t  MAX_RETRIES = 5;

constexpr uint8_t  LCD_SCREEN_REFRESH_RATE = 1; // how many times a second
constexpr uint8_t  LCD_I2C_ADDR = 0x27;
constexpr uint8_t  LCD_COLUMNS = 16;
constexpr uint8_t  LCD_ROWS = 2;

constexpr uint8_t  SPI_MISO_PIN = 19; // also labeled SO
constexpr uint8_t  SPI_CLK_PIN  = 18; // also labeled SCK
constexpr uint8_t  SPI_CS_PIN = 5; // sensor select pin

constexpr uint8_t  LOADCELL_DT_PIN = 17;
constexpr uint8_t  LOADCELL_SCK_PIN = 16;
constexpr float    LOADCELL_CAL_FACTOR = -417.0f; // value for a 5kg weighing scale, retrieved from the HX711_Load_Bar sketch

constexpr uint8_t  I2C_INA226_ADDRESS = 0x40;
constexpr uint8_t  BATTERY_CELLS = 3; // type here the amount of cells IN SERIES (S) of the battery used
constexpr float    INA226_MAX_CURRENT = 8.0f;
constexpr float    INA226_SHUNT_RESISTANCE = 0.01f;

constexpr uint8_t  TCRT_ANALOG_PIN = 33;
constexpr int16_t  TCRT_ANALOG_UPPER_THRESHOLD = 2200;
constexpr int16_t  TCRT_ANALOG_LOWER_THRESHOLD = 1800;
constexpr uint8_t  PROPELLER_BLADES_COUNT = 1; // I put tape on only one blade
constexpr uint16_t ZERO_FALLBACK_RPM_INTERVAL = 2000;

constexpr uint16_t BUZZER_DEFAULT_FREQUENCY = 800;
constexpr uint8_t  BUZZER_PWM_RESOLUTION = 8;
constexpr uint8_t  BUZZER_PIN = 23;

constexpr uint16_t ESC_FULL_THROTTLE_PULSE_WIDTH = 2000; // in microseconds
constexpr uint16_t ESC_IDLE_THROTTLE_PULSE_WIDTH = 1000; // in microseconds
constexpr uint16_t ESC_FREQUENCY = 50; // 20 ms
constexpr uint8_t  ESC_RESOLUTION = 16;
constexpr uint8_t  ESC_PIN = 27;

constexpr uint8_t  LED_RED_PIN = 26;
constexpr uint8_t  LED_GREEN_PIN = 25;

constexpr uint8_t INTERACT_BUTTON_PIN = 0; // GPIO0 should correspond to the BOOT button

constexpr float    alpha = 0.2f;

// INSTANTIATING

AsyncWebServer server(WEB_SERVER_PORT);

HX711 SCALE;
MAX6675 TEMP(SPI_CS_PIN, SPI_MISO_PIN, SPI_CLK_PIN);
LCD_I2C LCD(LCD_I2C_ADDR, LCD_COLUMNS, LCD_ROWS);
INA226 INA(I2C_INA226_ADDRESS);

// CUSTOM CHARS FOR THE LCD1602

uint8_t degree[8] = { 0b00110, 0b01001, 0b01001, 0b00110, 0, 0, 0, 0 };

// STATES

bool propellerDetected = false;
bool hasLastPass = false;

uint32_t lastPropFlyoverTimestamp = 0;

volatile float rpm = 0.0f;
volatile float temp = 0.0f;
volatile float mass = 0.0f;
volatile float power = 0.0f;
volatile float voltage = 0.0f;
volatile float current = 0.0f;

// TEST BENCH

uint16_t usToDuty(uint16_t pulseWidth) {
  float duty = 65536.0f * (pulseWidth / (1000000.0f / ESC_FREQUENCY));
  if (duty >= 65535.0f) return 65535;
  return (uint16_t)(duty + 0.5f); // rounds the value by truncation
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

  int8_t rssi = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : -99; // -128 to 127 expected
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
    request->send(200, "text/plain", "Hello World");
  });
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

  xTaskCreatePinnedToCore(MAX6675Task, "MAX6675Task", 4096, NULL, 1, NULL, 0);
}

void initHX711() {
  SCALE.begin(LOADCELL_DT_PIN, LOADCELL_SCK_PIN);
	SCALE.set_scale(LOADCELL_CAL_FACTOR);
	SCALE.tare(10);  // gets rid of the initial enormous offset

  bool ready = SCALE.wait_ready_timeout();
  if (!ready) {
    Serial.println(F("HX711 unavailable"));
    return;
  }

  Serial.println(F("HX711 available"));

  mass = SCALE.get_units();

  xTaskCreatePinnedToCore(HX711Task, "HX711Task", 4096, NULL, 1, NULL, 0);
}

void initINA226() {
  Wire.begin();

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

  voltage = INA.getBusVoltage();
  current = INA.getCurrent();

  xTaskCreatePinnedToCore(INA226Task, "INA226Task", 4096, NULL, 1, NULL, 0);
}

void initTCRT5000() {
  xTaskCreatePinnedToCore(TCRT5000Task, "TCRT5000Task", 4096, NULL, 1, NULL, 0);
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
  ledcWrite(ESC_PIN, usToDuty(ESC_IDLE_THROTTLE_PULSE_WIDTH));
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

    temp += alpha * (currentValue - temp);

    Serial.printf("temp:%.2f\n", temp);
    vTaskDelay(pdMS_TO_TICKS(10));//250));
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

    mass += alpha * (currentValue - mass);

    Serial.printf("mass:%.2f\n", mass);
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void INA226Task(void *parameter) {
  for (;;) {
    if (!INA.waitConversionReady(1000)) {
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

    voltage += alpha * (currentVoltageValue - voltage);
    current += alpha * (currentCurrentValue - current);

    Serial.printf("voltage:%.2f\n", voltage);
    Serial.printf("current:%.2f\n", current);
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
          float measuredRpm = (1000.0f / delta) / PROPELLER_BLADES_COUNT * 60.0f;
          rpm += alpha * (measuredRpm - rpm);
        }
      } else {
        hasLastPass = true;
      }

      lastPropFlyoverTimestamp = now;
    }

    if (now - lastPropFlyoverTimestamp > ZERO_FALLBACK_RPM_INTERVAL && rpm != 0.0f) {
      rpm = 0.0f;
      propellerDetected = false;
    }

    Serial.printf("rpm:%.2f\n", rpm);
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

bool waitButtonPressAndRelease(uint8_t pin, uint32_t timeoutMs = 0) {
  uint32_t start = millis();

  while (timeoutMs == 0 || (millis() - start) < timeoutMs) {
    if (digitalRead(pin) == LOW) {
      delay(25); // debounce

      if (digitalRead(pin) == LOW) { // simple check to see if it's noise
        while (digitalRead(pin) == LOW) delay(10); // waits till release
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
      delay(25); // debounce
      if (digitalRead(INTERACT_BUTTON_PIN) == LOW) { // simple check to see if it's noise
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

    ledcWrite(ESC_PIN, usToDuty(ESC_FULL_THROTTLE_PULSE_WIDTH));

    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print(F(" PWM SET TO MAX "));
    LCD.setCursor(0, 1);
    LCD.print(F(">PLUG THE LIPO"));

    beep();

    delay(5000);

    ledcWrite(ESC_PIN, usToDuty(ESC_IDLE_THROTTLE_PULSE_WIDTH));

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
  }

  runup();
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
  LCD.print(F("T: 0%"));
  
  beep();
  delay(500);

  ledcWrite(BUZZER_PIN, 128);
  flickerLED();
  toggleLED(true); // red
  ledcWrite(BUZZER_PIN, 0);

  for (int i = ESC_IDLE_THROTTLE_PULSE_WIDTH; i <= ESC_FULL_THROTTLE_PULSE_WIDTH; i += 100) {
    uint16_t dutyCycle = usToDuty(i);
    float percent = (float)(i - ESC_IDLE_THROTTLE_PULSE_WIDTH) / (ESC_FULL_THROTTLE_PULSE_WIDTH - ESC_IDLE_THROTTLE_PULSE_WIDTH) * 100.0f + 0.5f;

    ledcWrite(ESC_PIN, dutyCycle);

    Serial.printf("Throttle set to %d%%\n", percent);

    char line[17] = {};
    snprintf(line, sizeof(line), "T: %d%%", percent);

    LCD.setCursor(0, 1);
    LCD.print(F("                "));
    LCD.setCursor(0, 1);
    LCD.print(line);

    delay(1000);
  }

  ledcWrite(ESC_PIN, usToDuty(ESC_IDLE_THROTTLE_PULSE_WIDTH));
  toggleLED(false); // green
  beep();

  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print(F("     RUN-UP     "));
  LCD.setCursor(0, 1);
  LCD.print(F("   COMPLETED!   "));

  delay(2000);

  LCD.clear();
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  // Startup sequence
  initLCD();
  initWiFi();
  initWebServer();
  initSensors();
  promptCalibrate();
}

void loop() {

}
