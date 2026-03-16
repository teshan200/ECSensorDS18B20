#include <ECSensorDS18B20.h>

static const uint8_t ONE_WIRE_BUS = 2;
static const uint8_t EC_READ_PIN = A0;
static const uint8_t EC_POWER_PIN = A1;

ECSensorDS18B20 ecSensor(
    ONE_WIRE_BUS,
    EC_READ_PIN,
    EC_POWER_PIN,
    1000,
    0.019f,
    1.96f,
    0.5f,
    5.0f);

void setup() {
  Serial.begin(9600);
  ecSensor.begin();
  Serial.println("EC Sensor with DS18B20 (Library)");
}

void loop() {
  ECReading reading = ecSensor.read();

  if (!reading.valid) {
    Serial.println("ERROR: Sensor read failed (check DS18B20 and EC wiring).");
  } else {
    Serial.print("EC: ");
    Serial.print(reading.ecMsPerCm, 3);
    Serial.print(" mS/cm  |  ");
    Serial.print(reading.ppm);
    Serial.print(" ppm  |  ");
    Serial.print(reading.temperatureC, 2);
    Serial.println(" *C");
  }

  delay(6000);
}
