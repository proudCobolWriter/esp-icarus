#include <LCD_I2C.h>  // pick the one by Blackhack

// MACRO DEFINED CONSTANTS

#define I2C_LCD_ADDR 0x27
#define LCD_COLUMNS 16
#define LCD_ROWS 2

// CONSTANTS

// not really necessary --> constexpr uint8_t TCRT_DIGITAL_PIN = 27;
constexpr uint8_t TCRT_ANALOG_PIN = 33;

constexpr int16_t ANALOG_UPPER_THRESHOLD = 2200;
constexpr int16_t ANALOG_LOWER_THRESHOLD = 1800;

constexpr uint8_t PROPELLER_BLADES_COUNT = 1; // I put tape on only one blade

constexpr uint16_t SCREEN_UPDATE_INTERVAL = 500;
constexpr uint16_t ZERO_FALLBACK_RPM_INTERVAL = 2000;

// INSTANTIATING

LCD_I2C LCD(I2C_LCD_ADDR, LCD_COLUMNS, LCD_ROWS);

// STATES

bool propellerDetected = false;
bool hasLastPass = false;

uint32_t lastPassTimestamp = 0;
uint32_t lastScreenUpdateTimestamp = 0;

float rpm = 0.0f;

void setup() {
  Serial.begin(115200);

  LCD.begin();
  LCD.backlight();
  LCD.noAutoscroll();
  LCD.setCursor(0, 0);

  LCD.print(F("  >RPM MONITOR  "));
  LCD.setCursor(0, 1);
  LCD.print(F("  TCRT5000 INIT!  "));

  delay(1000);

  // pinMode(TCRT_DIGITAL_PIN, INPUT);
}

void loop() {
  int16_t analogValue = analogRead(TCRT_ANALOG_PIN);  // by default, the ESP32's ADC resolution is 12 bits, so expect values between 0 and 4095.
  uint32_t now = millis();

  // the analog comparator is redundant
  // bool objectDetected = digitalRead(TCRT_DIGITAL_PIN) == LOW;
  // Serial.println(objectDetected ? "There's an object detected" : "No object detected");

  if (propellerDetected && analogValue > ANALOG_UPPER_THRESHOLD) propellerDetected = false;
  if (!propellerDetected && analogValue < ANALOG_LOWER_THRESHOLD) {
    propellerDetected = true;

    if (hasLastPass) {
      uint32_t delta = now - lastPassTimestamp;
      if (delta > 0) {
        rpm = (1000.0f / delta) / PROPELLER_BLADES_COUNT * 60.0f;
      }
    } else {
      hasLastPass = true;
    }

    lastPassTimestamp = now;
  }

  if (now - lastPassTimestamp > ZERO_FALLBACK_RPM_INTERVAL && rpm != 0.0f) {
    rpm = 0.0f;
    propellerDetected = false;
  }

  // For the Serial Monitor
  Serial.printf("propeller_detected:%i\n", propellerDetected ? 1 : 0);
  Serial.printf("raw:%i\n", analogValue);
  Serial.printf("rpm:%.2f\n", rpm);

  // For the LCD1602 screen
  if (now - lastScreenUpdateTimestamp > SCREEN_UPDATE_INTERVAL) {
    char line1[17];
    char line2[17];

    snprintf(line1, sizeof(line1), "RPM: %.2f", rpm);
    snprintf(line2, sizeof(line2), "Raw: %i", analogValue);

    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print(line1);
    LCD.setCursor(0, 1);
    LCD.print(line2);

    lastScreenUpdateTimestamp = now;
  }

  // delay(100);
}
