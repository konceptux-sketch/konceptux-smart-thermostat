#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

constexpr uint8_t PIN_ONE_WIRE = 4;          // DS18B20 data line, 4.7k pull-up to 3V3
constexpr uint32_t READ_INTERVAL_MS = 2000;
constexpr uint32_t CONVERSION_MS = 750;      // worst case at 12-bit resolution

OneWire oneWire(PIN_ONE_WIRE);
DallasTemperature sensors(&oneWire);

DeviceAddress probe;
bool probeFound = false;
bool converting = false;
uint32_t lastRequestMs = 0;

bool findProbe() {
    sensors.begin();                         // rescans the bus
    if (!sensors.getAddress(probe, 0)) return false;
    sensors.setResolution(probe, 12);
    return true;
}

void setup() {
    Serial.begin(115200);
    delay(2000);                             // give USB serial time to reconnect
    Serial.println("Fridge monitor starting");

    sensors.setWaitForConversion(false);     // don't block while the probe measures
}

void loop() {
    const uint32_t now = millis();

    // Step 1: ask the probe to start a measurement
    if (!converting && now - lastRequestMs >= READ_INTERVAL_MS) {
        lastRequestMs = now;

        if (!probeFound) {
            probeFound = findProbe();
            if (!probeFound) {
                Serial.println("No probe found. Check wiring and the pull-up resistor.");
                return;
            }
            Serial.println("Probe found");
        }

        sensors.requestTemperaturesByAddress(probe);
        converting = true;
    }

    // Step 2: collect the result once the conversion time has passed
    if (converting && millis() - lastRequestMs >= CONVERSION_MS) {
        converting = false;
        const float tempC = sensors.getTempC(probe);

        if (tempC == DEVICE_DISCONNECTED_C) {
            probeFound = false;
            Serial.println("Probe disconnected");
        } else {
            Serial.printf("Temperature: %.2f C\n", tempC);
        }
    }
}