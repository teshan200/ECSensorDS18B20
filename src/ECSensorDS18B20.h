#pragma once

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

struct ECReading {
  bool valid;
  float temperatureC;
  float ecMsPerCm;
  int ppm;
};

class ECSensorDS18B20 {
 public:
  ECSensorDS18B20(
      uint8_t oneWirePin,
      uint8_t ecReadPin,
      uint8_t ecPowerPin,
      int resistorOhms = 1000,
      float tempCoef = 0.019f,
      float kFactor = 1.96f,
      float ppmConversion = 0.5f,
      float vin = 5.0f);

  void begin();
  ECReading read();
  float calibrateK(float calibrationPpm, uint8_t samples = 10, unsigned long sampleDelayMs = 6000);

  void setKFactor(float kFactor);
  float getKFactor() const;

 private:
  uint8_t _oneWirePin;
  uint8_t _ecReadPin;
  uint8_t _ecPowerPin;
  int _r1;
  float _tempCoef;
  float _kFactor;
  float _ppmConversion;
  float _vin;

  OneWire _oneWire;
  DallasTemperature _sensors;

  float readTemperatureC();
  float readRawAdcAverage(uint8_t reads = 2);
};
