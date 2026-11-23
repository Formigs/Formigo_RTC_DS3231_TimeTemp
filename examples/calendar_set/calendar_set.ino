#include "Formigo_RTC_DS3231_TimeTemp.h"

constexpr size_t PIN_SDA = put_a_pin;
constexpr size_t PIN_SCL = put_a_pin;

RTC3231 Rtc(Wire, 0x68); // If we want to be explicit about the address of the RTC
// RTC3231 Rtc(Wire); // Works too, defaults to 0x68

DateTimeStore Dates; // To store the date and time information

void setup()
{
  delay(1000);
  Serial.begin(115200);
  delay(1000);

  Wire.begin(PIN_SDA, PIN_SCL); // Start I2C bus

  // Set the dates and time wanted into the DateTimeStore created.
  Dates.year = 2026;
  Dates.month = 5;
  Dates.day = 10;
  Dates.hours = 12;
  Dates.minutes = 45;
  Dates.seconds = 10;

  // This sets the time in the RTC. Pass the previously created DateTimeStore with valid values to it.
  Rtc.SetTime(Dates);  
}

void loop()
{
}