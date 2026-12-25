// Forked from https://github.com/RobTillaart/MAX6675. Kudos to RobTillaart

#include "MAX6675.h" // library by you guessed it, RobTillaart
#include <LCD_I2C.h> // pick the one by Blackhack

// MACRO DEFINED CONSTANTS

#define I2C_LCD_ADDR 0x27
#define LCD_COLUMNS 16
#define LCD_ROWS 2

// TYPED CONSTANTS

constexpr uint8_t LCD_SCREEN_REFRESH_RATE = 1; // how many times a second

constexpr uint8_t SPI_MISO_PIN = 19; // also labeled SO
constexpr uint8_t SPI_CLK_PIN  = 18; // also labeled SCK
constexpr uint8_t SPI_CS_PIN = 5; // sensor select pin

// INSTANTIATING

MAX6675 TEMP(SPI_CS_PIN, SPI_MISO_PIN, SPI_CLK_PIN);
LCD_I2C LCD(I2C_LCD_ADDR, LCD_COLUMNS, LCD_ROWS);

// CUSTOM CHARS FOR THE LCD1602

uint8_t degree[8] = { 0b00110, 0b01001, 0b01001, 0b00110, 0, 0, 0, 0 };

// STATES

uint32_t start, stop;
uint32_t lcd_cooldown = millis();

float temp = 0;

void setup()
{
  Serial.begin(115200);

  LCD.begin();
  LCD.backlight();
  LCD.noAutoscroll();
  LCD.setCursor(0, 0);
  LCD.createChar(0, degree);

  LCD.print(F("  THERMOCOUPLE  "));
  LCD.setCursor(0, 1);
  LCD.print(F("  MAX6675 INIT  "));

  Serial.println(__FILE__);
  Serial.print("MAX6675_LIB_VERSION: ");
  Serial.println(MAX6675_LIB_VERSION);
  Serial.println();

  delay(250);

  SPI.begin();

  TEMP.begin();

  TEMP.setSPIspeed(4000000);
  TEMP.setOffset(0);

  int status = TEMP.read();
  if (status != 0) Serial.println(status);

  temp = TEMP.getCelsius();
}


void loop()
{
  start = micros();

  int status = TEMP.read();

  stop = micros();

  float currentValue = TEMP.getCelsius();

  // the 0.2 factor is for the low pass filter (linear interpolation)
  temp += 0.2 * (currentValue - temp);

  // Serial Plotter compatible
  Serial.print("current_temp:");
  Serial.println(currentValue);

  Serial.print("smooth_temp:");
  Serial.println(temp);

  Serial.print("status:");
  Serial.println(status);

  Serial.print("delay:");
  Serial.println(stop - start);

  const uint32_t now = millis();
  if (now - lcd_cooldown >= (1.0f / LCD_SCREEN_REFRESH_RATE) * 1000) {
    char line1[17];
    char line2[17];

    snprintf(line1, sizeof(line1), "Temp: %.2f\10C", currentValue);
    snprintf(line2, sizeof(line2), "Average: %.2f\10C", temp);

    LCD.clear();

    LCD.setCursor(0, 0);
    LCD.print(line1);

    LCD.setCursor(0, 1);
    LCD.print(line2);

    lcd_cooldown = now;
  };

  delay(250);
}
