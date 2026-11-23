#include "Formigo_RTC_DS3231_TimeTemp.h"


RTC3231::RTC3231(TwoWire &wire, const uint8_t device_address)
  : _wire(wire), _deviceAddress(device_address) {}


/*   Register Operations  */
ResponseStatus RTC3231::CheckTransmission(const uint8_t error)
{
  switch(error)
  {
    case 0:
      return TRANSMISSION_SUCCESS;
    case 1:
      return TRANSMISSION_DATA_TOO_LONG;
    case 2:
      return TRANSMISSION_NACK_ADDRESS;
    case 3:
      return TRANSMISSION_NACK_DATA;
    case 4:
      return TRANSMISSION_OTHER;
    case 5:
      return TRANSMISSION_TIMEOUT;
    default:
      return TRANSMISSION_OTHER_ERRORS;
  }
}

ResponseStatus RTC3231::RegRead()  // This will read all registers and store in the RegisterStore
{
  // Point to first register and check response
  _wire.beginTransmission(_deviceAddress);
  _wire.write(RegSeconds);
  ResponseStatus responsePointer = CheckTransmission(_wire.endTransmission());

  if(responsePointer != TRANSMISSION_SUCCESS)
  {
    return responsePointer;
  }
  
  // Request all bytes from all registers
  uint8_t responseRequest;
  responseRequest = _wire.requestFrom(_deviceAddress, RegisterCount);

  if(responseRequest != RegisterCount)
  {
    return REQUEST_RESPONSE_NOT_MATCH_REQUEST_BYTES;
  }

  for(int i = 0; i < RegisterCount && _wire.available(); i++)
  {
    RegisterStore[i] = _wire.read();
  }

  return REQUEST_SUCCESS; 
}


ResponseStatus RTC3231::RegWrite(const uint8_t address, uint8_t writing) // Write to a specific register
{
  _wire.beginTransmission(_deviceAddress);
  _wire.write(address);
  _wire.write(writing);
  ResponseStatus writeTransmission = CheckTransmission(_wire.endTransmission());

  return writeTransmission;
}


/*   Helpers  */
uint8_t RTC3231::BcdConv(uint8_t reg_value, bool is_write)
{
  uint8_t regHn;
  uint8_t regLn;
  uint8_t regFn;

  if(is_write)
  {
    regHn = reg_value / 10;
    regLn = reg_value % 10;

    regFn = (regHn << 4) | regLn;
  }
  else
  {
    regHn = reg_value >> 4;
    regLn = reg_value & 0xF;

    regFn = regHn * 10 + regLn;
  }

  return regFn;
}

uint8_t RTC3231::DayOfWeek(int y, uint8_t m, uint8_t d) // Sakamoto's method
{
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if(m < 3) 
  {
    y--;
  }
  uint8_t dayOfWeek = (y + y/4 - y/100 + y/400 + t[m - 1] + d) % 7; // 0 = Sunday, 6 = Saturday

  // Here switch so that Sunday is 7 instead
  if (dayOfWeek == 0)
  {
    dayOfWeek = 7;
  }

  return dayOfWeek;
}


/*  Time Operations  */
bool RTC3231::IsValidTime()
{
  ResponseStatus response = RegRead();
  if(response != REQUEST_SUCCESS)
  {
    return false;
  }

  return !(RegisterStore[RegControlStatus] >> 7);  // bit 7 when set means the calendar is invalid while clear means its valid -> Status Register (0Fh) at https://www.analog.com/media/en/technical-documentation/data-sheets/ds3231.pdf
}

ResponseStatus RTC3231::SetTime(const DateTimeStore &date_time_store)
{
  constexpr uint8_t daysMonths[12] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

  uint8_t second = date_time_store.seconds;
  uint8_t minute = date_time_store.minutes;
  uint8_t hour = date_time_store.hours;
  uint8_t day = date_time_store.day;
  uint8_t month = date_time_store.month;
  int yearFull = date_time_store.year;
  uint8_t year = yearFull-BaseYear;

  // Base checks
  //// Seconds 0-59, minutes 0-59, hours 0-23, year 0-99, day 1-31, month 1-12
  if(second > 59 || minute > 59 || hour > 23 || year > 99 || day < 1 || day > 31 || month < 1 || month > 12)
  {
    return OPERATION_INCORRECT_SIZE;
  }

  // Condition to days that exist in each month so users don't put 31days into 30day's month, or even 0
  if(day > daysMonths[month-1] || day < 1)
  {
    return OPERATION_INCORRECT_SIZE;
  }

  // Leap year check
  if(month == 2 && day == 29)
  {
    bool isLeapYear = (yearFull % 400 == 0) || (yearFull % 4 == 0 && yearFull % 100 != 0);

    if(!isLeapYear)
    {
      return OPERATION_INCORRECT_SIZE;
    }
  }


  ResponseStatus response = RegRead();
  if(response != REQUEST_SUCCESS)
  {
    return response;
  }
  uint8_t status = RegisterStore[RegControlStatus] & ~0x80; // Keep same bits except for the 7th bit. Clear it

  uint8_t weekDay = DayOfWeek( yearFull, month, day );

  // Write to the registers
  _wire.beginTransmission(_deviceAddress);
  _wire.write(RegSeconds);
  _wire.write(BcdConv(second, true));
  _wire.write(BcdConv(minute, true));
  _wire.write(BcdConv(hour, true));
  _wire.write(BcdConv(weekDay, true));
  _wire.write(BcdConv(day, true));
  _wire.write(BcdConv(month, true) & 0x7F);
  _wire.write(BcdConv(year, true));
  ResponseStatus writeTransmission = CheckTransmission(_wire.endTransmission());
  if(writeTransmission != TRANSMISSION_SUCCESS)
  {
    return writeTransmission;
  }

  // Clear bit 7 of RegControlStatus. This bit is for validity of the calendar.
  writeTransmission = RegWrite(RegControlStatus, status);
  if(writeTransmission != TRANSMISSION_SUCCESS)
  {
    return writeTransmission;
  }

  return OPERATION_SUCCESS;
}

ResponseStatus RTC3231::Reset() // Reset to 2000-01-01T00:00:00 - Wednesday
{
  DateTimeStore resetDates;

  resetDates.seconds = 0;
  resetDates.minutes = 0;
  resetDates.hours = 0;
  resetDates.day = 1;
  resetDates.month = 1;
  resetDates.year = BaseYear;

  ResponseStatus set = SetTime(resetDates);
  return set;
}

ResponseStatus RTC3231::Now(DateTimeStore &date_time_store)
{
  ResponseStatus response = RegRead();
  if(response != REQUEST_SUCCESS)
  {
    return response;
  }

  int year = BcdConv(RegisterStore[RegYear], false) + BaseYear;
  uint8_t month = BcdConv(RegisterStore[RegMonthCentury], false);
  uint8_t day = BcdConv(RegisterStore[RegDate], false);

  uint8_t hour = BcdConv(RegisterStore[RegHour], false);
  uint8_t minute = BcdConv(RegisterStore[RegMinutes], false);
  uint8_t second = BcdConv(RegisterStore[RegSeconds], false);

  uint8_t dayOfWeek = BcdConv(RegisterStore[RegDay], false);

  // Store the "raw" numbers
  date_time_store.year = year;
  date_time_store.month = month;
  date_time_store.day = day;
  date_time_store.hours = hour;
  date_time_store.minutes = minute;
  date_time_store.seconds = second;
  date_time_store.weekDay = dayOfWeek;

  return OPERATION_SUCCESS;
}


ResponseStatus RTC3231::NowIso(DateTimeStore &date_time_store, char *text, const uint8_t text_size)
{
  ResponseStatus response = Now(date_time_store);
  if(response != OPERATION_SUCCESS)
  {
    return response;
  }

  if(text_size >= isoDateTimeSize) // if its the same size/bigger than the biggest one, write the biggest one
  {
    snprintf(text, text_size, "%d-%02d-%02dT%02d:%02d:%02d", date_time_store.year, date_time_store.month, date_time_store.day, date_time_store.hours, date_time_store.minutes, date_time_store.seconds);
    return OPERATION_SUCCESS;
  }

  switch(text_size)
  {
    case isoDateSize:
      snprintf(text, text_size, "%d-%02d-%02d", date_time_store.year, date_time_store.month, date_time_store.day);
      return OPERATION_SUCCESS;

    case isoTimeSize:
      snprintf(text, text_size, "%02d:%02d:%02d", date_time_store.hours, date_time_store.minutes, date_time_store.seconds);
      return OPERATION_SUCCESS;

    default:
      return OPERATION_INCORRECT_SIZE;
  }
}


/*  Temperature Operations  */
float RTC3231::GetTemperature()
{
  ResponseStatus response = RegRead();
  if(response != REQUEST_SUCCESS)
  {
    return -100.0;
  }

  int8_t intPart = RegisterStore[RegMsbTemp];
  uint8_t decimalPart = RegisterStore[RegLsbTemp] >> 6;

  return intPart + decimalPart*0.25 ;
}