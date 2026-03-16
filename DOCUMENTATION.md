# ECSensorDS18B20 — Full Documentation

## 1) Overview
`ECSensorDS18B20` is an Arduino library that reads:
- **Electrical Conductivity (EC)** from an analog resistor-divider probe circuit
- **Temperature** from a DS18B20 sensor

It then applies temperature compensation to normalize EC to **25°C** and provides:
- EC in **mS/cm**
- Estimated **PPM**
- Raw validity status (`valid`)

---

## 2) Features
- DS18B20 temperature integration (`OneWire` + `DallasTemperature`)
- Temperature-compensated EC at 25°C
- PPM conversion output
- Configurable constants (`R1`, `K`, temperature coefficient, PPM factor, supply voltage)
- K-factor calibration helper method

---

## 3) Requirements
- Arduino IDE 1.8.x+ or Arduino IDE 2.x
- Library dependencies:
  - `OneWire`
  - `DallasTemperature`
- Compatible boards: Any board with analog input and digital I/O (UNO/Nano/Mega/ESP32/ESP8266, etc.)

> On 3.3V boards, set constructor `vin` to your real analog reference/supply if not 5.0V.

---

## 4) Installation

### Option A: Manual install
1. Copy the folder `ECSensorDS18B20` into your Arduino libraries folder:
   - Windows: `Documents/Arduino/libraries/`
2. Restart Arduino IDE.
3. Install `OneWire` and `DallasTemperature` from **Library Manager**.

### Option B: ZIP install
1. Zip the `ECSensorDS18B20` folder.
2. Arduino IDE → **Sketch** → **Include Library** → **Add .ZIP Library...**
3. Install dependencies from Library Manager.

---

## 5) Wiring

## EC Probe Circuit
- One EC probe pin → **GND**
- Other EC probe pin → node with:
  - **1kΩ resistor** to `EC_READ_PIN` (default `A0`)
  - `EC_POWER_PIN` (default `A1`) used as switched excitation source

## DS18B20
- `GND` → Arduino GND
- `VCC` → 5V (or board logic voltage, depending on sensor module)
- `DATA` → `ONE_WIRE_BUS` (default `D2`)
- **4.7kΩ pull-up** between `DATA` and `VCC`

---

## 6) Quick Start

```cpp
#include <ECSensorDS18B20.h>

ECSensorDS18B20 ecSensor(
  2,      // oneWirePin
  A0,     // ecReadPin
  A1,     // ecPowerPin
  1000,   // resistorOhms (R1)
  0.019f, // tempCoef
  1.96f,  // kFactor
  0.5f,   // ppmConversion
  5.0f    // vin
);

void setup() {
  Serial.begin(9600);
  ecSensor.begin();
}

void loop() {
  ECReading r = ecSensor.read();
  if (r.valid) {
    Serial.print("EC: ");
    Serial.print(r.ecMsPerCm, 3);
    Serial.print(" mS/cm, PPM: ");
    Serial.print(r.ppm);
    Serial.print(", Temp: ");
    Serial.println(r.temperatureC, 2);
  } else {
    Serial.println("Read failed");
  }
  delay(6000);
}
```

Also see: `examples/BasicRead/BasicRead.ino`.

---

## 7) API Reference

## Data Structure

### `struct ECReading`
- `bool valid`  
  `true` when a complete reading is successful.
- `float temperatureC`  
  Measured DS18B20 temperature in °C.
- `float ecMsPerCm`  
  Temperature-compensated EC normalized to 25°C, in mS/cm.
- `int ppm`  
  PPM estimate derived from compensated EC.

## Class

### `ECSensorDS18B20(...)` constructor
```cpp
ECSensorDS18B20(
  uint8_t oneWirePin,
  uint8_t ecReadPin,
  uint8_t ecPowerPin,
  int resistorOhms = 1000,
  float tempCoef = 0.019f,
  float kFactor = 1.96f,
  float ppmConversion = 0.5f,
  float vin = 5.0f
)
```

Parameters:
- `oneWirePin`: DS18B20 data pin.
- `ecReadPin`: Analog input pin where EC divider voltage is measured.
- `ecPowerPin`: Pin driven HIGH/LOW to excite EC probe during measurement.
- `resistorOhms`: Known series resistor value (R1), default `1000`.
- `tempCoef`: EC temperature coefficient, default `0.019`.
- `kFactor`: Probe cell constant factor, default `1.96`.
- `ppmConversion`: PPM factor (`0.5` common, some meters use `0.7`).
- `vin`: Supply/ADC reference voltage used for divider math.

### `void begin()`
Initializes pins and DS18B20 sensor.

### `ECReading read()`
Performs one full read cycle:
1. Reads temperature from DS18B20
2. Powers EC circuit and averages ADC samples
3. Calculates EC and compensates to 25°C
4. Converts to PPM

Returns `ECReading` with `valid=false` on failure.

### `float calibrateK(float calibrationPpm, uint8_t samples = 10, unsigned long sampleDelayMs = 6000)`
Calculates and updates K-factor based on known calibration solution.

Returns:
- New K-factor on success
- `NAN` on failure

### `void setKFactor(float kFactor)`
Sets internal K-factor.

### `float getKFactor() const`
Returns current K-factor.

---

## 8) Calibration Guide (K-factor)

Use a known calibration solution (for example 706 ppm) and stable temperature conditions.

Suggested steps:
1. Rinse probe with distilled water and dry gently.
2. Place probe in calibration solution.
3. Let temperature stabilize.
4. Call:
   ```cpp
   float newK = ecSensor.calibrateK(706.0f, 10, 6000);
   ```
5. If `newK` is valid (not `NAN`), store and reuse it at startup:
   ```cpp
   ecSensor.setKFactor(newK);
   ```

For production, save calibrated K to EEPROM/Preferences and reload on boot.

---

## 9) Math Used

Given averaged ADC value `A`:

- Voltage drop:
  \[
  V_{drop} = \frac{V_{in} \cdot A}{1024}
  \]

- Water/probe equivalent resistance:
  \[
  R_{water} = \frac{V_{drop} \cdot R_1}{V_{in} - V_{drop}}
  \]

- Raw EC:
  \[
  EC = \frac{1000}{R_{water} \cdot K}
  \]

- EC compensated to 25°C:
  \[
  EC_{25} = \frac{EC}{1 + \alpha(T - 25)}
  \]

Where:
- `K` = probe/cell constant
- `\alpha` = temperature coefficient (`tempCoef`)
- `T` = measured temperature (°C)

- PPM estimate:
  \[
  PPM = EC_{25} \cdot (ppmConversion \cdot 1000)
  \]

---

## 10) Typical Configuration Values
- `resistorOhms`: `1000`
- `tempCoef`: `0.019`
- `kFactor`: usually near `~1.0` to `~2.5` depending on probe/circuit; must calibrate
- `ppmConversion`: `0.5` (common), `0.7` (some meter ecosystems)
- `vin`: `5.0` on Uno/Nano default reference, or your board’s real ADC reference

---

## 11) Error Handling
`read()` returns `valid=false` when:
- DS18B20 is disconnected or unreadable
- Divider math becomes invalid (`Vin - Vdrop <= 0`)
- Derived resistance/parameters are non-physical

Always check `reading.valid` before using values.

---

## 12) Troubleshooting
- **Always 0 or invalid read**
  - Verify DS18B20 wiring and pull-up resistor.
  - Confirm `EC_READ_PIN` is analog-capable.
- **Readings too high/low**
  - Re-check `R1` actual resistance with a multimeter.
  - Calibrate K-factor again with fresh solution.
  - Verify `vin` matches real ADC reference.
- **Noisy values**
  - Add shielding/shorter wires for probe signal.
  - Increase sample count or add filtering in your sketch.
  - Keep probe and wires away from switching power supplies.

---

## 13) Best Practices
- Warm up and stabilize sensor before taking critical readings.
- Keep calibration and measurement temperatures close.
- Rinse probe between solutions.
- Recalibrate periodically.
- Save calibrated K in non-volatile memory.

---

## 14) Known Limitations
- Uses a simple AC-excitation approximation by switched pin powering; long-term electrode polarization and analog front-end design still affect accuracy.
- PPM is a converted estimate and depends on chosen conversion factor.
- ADC reference stability directly affects EC calculation.

---

## 15) Version
Current version in `library.properties`: `1.0.0`.
