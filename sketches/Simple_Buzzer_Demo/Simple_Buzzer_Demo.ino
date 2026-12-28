// Core v3.0 LEDC API

#include <LCD_I2C.h>  // pick the one by Blackhack

// MACRO DEFINED CONSTANTS

// #define IS_ACTIVE_BUZZER

#define I2C_LCD_ADDR 0x27
#define LCD_COLUMNS 16
#define LCD_ROWS 2

// CONSTANTS

constexpr uint16_t SCREEN_UPDATE_INTERVAL = 250;

constexpr uint16_t MAX_FREQUENCY = 4800;
constexpr uint16_t MIN_FREQUENCY = 300;

constexpr uint8_t PWM_RESOLUTION = 8;
constexpr uint8_t BUZZER_PIN = 23;

// INSTANTIATING

LCD_I2C LCD(I2C_LCD_ADDR, LCD_COLUMNS, LCD_ROWS);

// STATES

uint32_t lastScreenUpdateTimestamp = 0;
uint16_t frequency = 1000; // 1 kHz, audible

void setup() {
  Serial.begin(115200);

  LCD.begin();
  LCD.backlight();
  LCD.noAutoscroll();
  LCD.setCursor(0, 0);

  LCD.print(F("  BUZZER TEST!  "));
  LCD.setCursor(0, 1);
  LCD.print(F(">FREQUENCY CHIRP "));

  delay(1000);
  
  LCD.clear();
  LCD.setCursor(0, 0);

  #ifdef IS_ACTIVE_BUZZER
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, HIGH);

    LCD.print(F("LCD ON"));
    LCD.setCursor(0, 1);
    LCD.print(F("Buzzer is active"));
  #else
    ledcAttach(BUZZER_PIN, frequency, PWM_RESOLUTION);
    ledcWrite(BUZZER_PIN, 128);

    LCD.print(F("Frequency: "));
  #endif
}

void loop() {
  #ifndef IS_ACTIVE_BUZZER
    uint32_t now = millis();

    frequency = (frequency + 10) % MAX_FREQUENCY;
    if (frequency < MIN_FREQUENCY) frequency = MIN_FREQUENCY;

    ledcChangeFrequency(BUZZER_PIN, frequency, PWM_RESOLUTION);

    // For the Serial Monitor
    Serial.printf("frequency:%i\n", frequency);

    // For the LCD1602 screen
    if (now - lastScreenUpdateTimestamp > SCREEN_UPDATE_INTERVAL) {
      LCD.setCursor(11, 0);
      LCD.print("     ");
      LCD.setCursor(11, 0);
      LCD.print(frequency);

      lastScreenUpdateTimestamp = now;
    }

    delay(50);
  #endif
}
