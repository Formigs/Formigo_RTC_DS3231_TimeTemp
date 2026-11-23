#pragma once

#include <Arduino.h>
#include <Wire.h>

/*   Documentation: https://www.analog.com/media/en/technical-documentation/data-sheets/ds3231.pdf   */

/* Time Registers */
constexpr uint8_t RegSeconds = 0x00;        // Range: 00–59
constexpr uint8_t RegMinutes = 0x01;        // Range: 00–59
constexpr uint8_t RegHour = 0x02;           // Range: 1-12 + AM/PM   |   00-23
constexpr uint8_t RegDay = 0x03;            // Range: 1-7
constexpr uint8_t RegDate = 0x04;           // Range: 01-31
constexpr uint8_t RegMonthCentury = 0x05;   // Range: 01-12 + Century
constexpr uint8_t RegYear = 0x06;           // Range: 00-99

/* Alarm 1 Registers - not used yet */
constexpr uint8_t RegAlarmOneSeconds = 0x07;    // Range: 00–59
constexpr uint8_t RegAlarmOneMinutes = 0x08;    // Range: 00–59
constexpr uint8_t RegAlarmOneHour = 0x09;       // Range: 1-12 + AM/PM   |   00-23
constexpr uint8_t RegAlarmOneDate = 0x0A;       // Range: 1-7  | 1-31

/* Alarm 2 Registers - not used yet  */
constexpr uint8_t RegAlarmTwoMinutes = 0x0B;   // Range: 00-59
constexpr uint8_t RegAlarmTwoHour = 0x0C;      // Range: 1-12 + AM/PM   |   00-23
constexpr uint8_t RegAlarmTwoDate = 0x0D;      // Range: 1-7  | 1-31 

/* Control Registers */
constexpr uint8_t RegControl = 0x0E;         // Range: N/A
constexpr uint8_t RegControlStatus = 0x0F;   // Range: N/A
constexpr uint8_t RegAgingOffset = 0x10;     // Range: N/A

/* Temperature Registers */
constexpr uint8_t RegMsbTemp = 0x11;         // Range: N/A
constexpr uint8_t RegLsbTemp = 0x12;         // Range: N/A


enum ResponseStatus {
  // https://docs.arduino.cc/language-reference/en/functions/communication/wire/endTransmission/
  TRANSMISSION_SUCCESS,         
  TRANSMISSION_DATA_TOO_LONG,
  TRANSMISSION_NACK_ADDRESS,
  TRANSMISSION_NACK_DATA,
  TRANSMISSION_OTHER,
  TRANSMISSION_TIMEOUT,
  TRANSMISSION_OTHER_ERRORS,

  // "Custom Errors"
  REQUEST_RESPONSE_NOT_MATCH_REQUEST_BYTES,
  REQUEST_SUCCESS,
  REQUEST_FAIL,
  OPERATION_SUCCESS,
  OPERATION_INCORRECT_SIZE
};

struct DateTimeStore {
  int year = 0;
  uint8_t month = 0;
  uint8_t day = 0;
  uint8_t weekDay = 0;
  uint8_t hours = 0;
  uint8_t minutes = 0;
  uint8_t seconds = 0;
};

// Use these sizes into NowIso() to get ISO outputs
constexpr uint8_t isoDateSize = 10+1; 
constexpr uint8_t isoTimeSize = 8+1;
constexpr uint8_t isoDateTimeSize = 19+1;

class RTC3231
{
  public:
    RTC3231(TwoWire &wire = Wire, const uint8_t device_address = 0x68); // default device address at 0x68
    bool IsValidTime();
    ResponseStatus SetTime(const DateTimeStore &date_time_store);
    ResponseStatus Reset();
    ResponseStatus Now(DateTimeStore &dateTime);
    ResponseStatus NowIso(DateTimeStore &date_time_store, char *text, const uint8_t text_size);
    float GetTemperature();
    

  private:
    int BaseYear = 2000; // by default it works for year 2000-2099
    uint8_t RegisterStore[RegLsbTemp+1];
    const uint8_t RegisterCount = sizeof(RegisterStore) / sizeof(RegisterStore[0]);
    TwoWire &_wire;
    const uint8_t _deviceAddress;
    ResponseStatus CheckTransmission(const uint8_t error);
    ResponseStatus RegRead();
    ResponseStatus RegWrite(const uint8_t address, uint8_t writing);
    uint8_t BcdConv(uint8_t reg_value, bool is_write);
    uint8_t DayOfWeek(int y, uint8_t m, uint8_t d);
};