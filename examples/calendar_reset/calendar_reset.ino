#include "Formigo_RTC_DS3231_TimeTemp.h"

constexpr size_t PIN_SDA = put_a_pin;
constexpr size_t PIN_SCL = put_a_pin;

RTC3231 Rtc(Wire, 0x68); // If we want to be explicit about the address of the RTC
// RTC3231 Rtc(Wire); // Works too

DateTimeStore Dates;            // To store the date and time information
char DateTime[isoDateTimeSize]; // char to display datetime 

void setup()
{
  delay(1000);
  Serial.begin(115200);
  delay(1000);

  Wire.begin(PIN_SDA, PIN_SCL); // Start I2C bus

  Rtc.Reset(); // Reset the RTC. Reset will set to 2000-01-01T00:00:00

  Rtc.NowIso(Dates, DateTime, isoDateTimeSize); // Get the calendar from the RTC with iso format
  Serial.println(DateTime); // Check the value
}

void loop()
{
}