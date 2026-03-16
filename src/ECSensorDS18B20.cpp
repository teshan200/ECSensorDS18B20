#include "ECSensorDS18B20.h"

ECSensorDS18B20::ECSensorDS18B20(
    uint8_t oneWirePin,
    uint8_t ecReadPin,
    uint8_t ecPowerPin,
    int resistorOhms,
    float tempCoef,
    float kFactor,
    float ppmConversion,
    float vin)
    : _oneWirePin(oneWirePin),
      _ecReadPin(ecReadPin),
      _ecPowerPin(ecPowerPin),
      _r1(resistorOhms),
      _tempCoef(tempCoef),
      _kFactor(kFactor),
      _ppmConversion(ppmConversion),
      _vin(vin),
      _oneWire(oneWirePin),
      _sensors(&_oneWire) {}

void ECSensorDS18B20::begin() {
  pinMode(_ecReadPin, INPUT);
  pinMode(_ecPowerPin, OUTPUT);
  _sensors.begin();
}

ECReading ECSensorDS18B20::read() {
  ECReading result;
  result.valid = false;
  result.temperatureC = NAN;
  result.ecMsPerCm = NAN;
  result.ppm = 0;

  float temperatureC = readTemperatureC();
  if (temperatureC == DEVICE_DISCONNECTED_C) {
    return result;
  }

  float adc = readRawAdcAverage(2);
  float vdrop = (_vin * adc) / 1024.0f;
  float denom = _vin - vdrop;
  if (denom <= 0.0001f || _kFactor <= 0.0f) {
    return result;
  }

  float rWater = (vdrop * _r1) / denom;
  if (rWater <= 0.0f) {
    return result;
  }

  float ec = 1000.0f / (rWater * _kFactor);
  float ecAt25 = ec / (1.0f + _tempCoef * (temperatureC - 25.0f));

  result.valid = true;
  result.temperatureC = temperatureC;
  result.ecMsPerCm = ecAt25;
  result.ppm = static_cast<int>(ecAt25 * (_ppmConversion * 1000.0f));
  return result;
}

float ECSensorDS18B20::calibrateK(float calibrationPpm, uint8_t samples, unsigned long sampleDelayMs) {
  if (samples == 0 || calibrationPpm <= 0.0f) {
    return NAN;
  }

  float calibrationEc = (calibrationPpm * 2.0f) / 1000.0f;
  float adcTotal = 0.0f;

  for (uint8_t index = 0; index < samples; index++) {
    adcTotal += readRawAdcAverage(2);
    if (sampleDelayMs > 0) {
      delay(sampleDelayMs);
    }
  }

  float adcAverage = adcTotal / samples;
  float temperatureC = readTemperatureC();
  if (temperatureC == DEVICE_DISCONNECTED_C) {
    return NAN;
  }

  float ecAtTemp = calibrationEc * (1.0f + (_tempCoef * (temperatureC - 25.0f)));
  float vdrop = (_vin * adcAverage) / 1024.0f;
  float denom = _vin - vdrop;
  if (denom <= 0.0001f) {
    return NAN;
  }

  float rWater = (vdrop * _r1) / denom;
  if (rWater <= 0.0f || ecAtTemp <= 0.0f) {
    return NAN;
  }

  float calculatedK = 1000.0f / (rWater * ecAtTemp);
  _kFactor = calculatedK;
  return calculatedK;
}

void ECSensorDS18B20::setKFactor(float kFactor) {
  _kFactor = kFactor;
}

float ECSensorDS18B20::getKFactor() const {
  return _kFactor;
}

float ECSensorDS18B20::readTemperatureC() {
  _sensors.requestTemperatures();
  return _sensors.getTempCByIndex(0);
}

float ECSensorDS18B20::readRawAdcAverage(uint8_t reads) {
  if (reads == 0) {
    reads = 1;
  }

  digitalWrite(_ecPowerPin, HIGH);
  float total = 0.0f;
  for (uint8_t index = 0; index < reads; index++) {
    total += analogRead(_ecReadPin);
  }
  digitalWrite(_ecPowerPin, LOW);

  return total / reads;
}
