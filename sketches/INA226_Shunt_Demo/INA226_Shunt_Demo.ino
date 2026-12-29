// Forked from https://github.com/RobTillaart/INA226. Kudos to RobTillaart

#include "INA226.h" // library by you guessed it, RobTillaart
#include <LCD_I2C.h> // pick the one by Blackhack

// MACRO DEFINED CONSTANTS

#define I2C_LCD_ADDR 0x27
#define LCD_COLUMNS 16
#define LCD_ROWS 2

// TYPED CONSTANTS

constexpr uint8_t BATTERY_CELLS = 3; // type here the amount of cells IN SERIES (S)

// INSTANTIATING

INA226 INA(0x40);
LCD_I2C LCD(I2C_LCD_ADDR, LCD_COLUMNS, LCD_ROWS);

void setup()
{
  Serial.begin(115200);

  LCD.begin();
  LCD.backlight();
  LCD.noAutoscroll();
  LCD.setCursor(0, 0);

  LCD.print(F("  SHUNT SENSOR  "));
  LCD.setCursor(0, 1);
  LCD.print(F("  INA226 INIT!  "));

  Serial.println();
  Serial.println(__FILE__);
  Serial.print("INA226_LIB_VERSION: ");
  Serial.println(INA226_LIB_VERSION);
  Serial.println();

  Wire.begin();
  if (!INA.begin() )
  {
    Serial.println("Could not connect. Fix and Reboot");
    while (1) {
      delay(1000);
    }
  }

  int err = INA.setMaxCurrentShunt(8.0, 0.01);
  if (err != 0) {
    Serial.print("Calibration error for the INA226: ");
    Serial.println(err);
  }

  delay(1500);
}


void loop()
{
  Serial.printf("\n%9s  %10s  %10s  %9s  %9s\n", "BUS", "SHUNT", "CURRENT", "POWER", "CELLS");

  for (int i = 0; i < 10; i++)
  {
    Serial.printf("%8.3fV  %8.3fmV  %8.3fmA  %8.3fW  %8.3fV\n",
      INA.getBusVoltage(),
      INA.getShuntVoltage_mV(),
      INA.getCurrent_mA(),
      INA.getPower_mW() / 1000.0f,
      INA.getBusVoltage() / BATTERY_CELLS
    );

    char line1[17];
    char line2[17];

    if (i / 2 % 2 == 0) {
      snprintf(line1, sizeof(line1), "Voltage: %.2fV", INA.getBusVoltage());
      snprintf(line2, sizeof(line2), "Amperage: %.2fA", INA.getCurrent());
    } else {
      snprintf(line1, sizeof(line1), "Power: %.2fW", INA.getPower());
      snprintf(line2, sizeof(line2), "Cells: %.2fA", INA.getBusVoltage() / BATTERY_CELLS);
    }

    LCD.clear();

    LCD.setCursor(0, 0);
    LCD.print(line1);

    LCD.setCursor(0, 1);
    LCD.print(line2);

    delay(1000);
  }
}
