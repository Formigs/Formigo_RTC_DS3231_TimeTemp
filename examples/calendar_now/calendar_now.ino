#include "Formigo_RTC_DS3231_TimeTemp.h"

constexpr size_t PIN_SDA = put_a_pin;
constexpr size_t PIN_SCL = put_a_pin;

RTC3231 Rtc(Wire, 0x68); // If we want to be explicit about the address of the RTC
// RTC3231 Rtc(Wire); // Works too

DateTimeStore Dates; // To store the date and time information

char Date[isoDateSize];         // char to display date
char Time[isoTimeSize];         // char to display time
char DateTime[isoDateTimeSize]; // char to display datetime 

void setup()
{
  delay(1000);
  Serial.begin(115200);
  delay(1000);

  Wire.begin(PIN_SDA, PIN_SCL); // Start I2C bus

  Rtc.NowIso(Dates, Date, isoDateSize);         // Get date only
  Rtc.NowIso(Dates, Time, isoTimeSize);         // Get time only
  Rtc.NowIso(Dates, DateTime, isoDateTimeSize); // Get date and time

  Serial.println(Date);
  Serial.println(Time);
  Serial.println(DateTime);
}

void loop()
{
}