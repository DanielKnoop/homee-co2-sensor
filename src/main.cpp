#include <Arduino.h>
#include <virtualHomee.hpp>
#include <virtualHomee/homee_defines.h>
#include "mhz19b.hpp"

#if defined(ESP8266)
#include <SoftwareSerial.h>
SoftwareSerial sensor(D2, D1);
#elif defined(ESP32)
HardwareSerial sensor(2);
#endif

#ifndef pSSID
#define pSSID ""
#endif
#ifndef pWLANPASSWORD
#define pWLANPASSWORD ""
#endif

namespace {
mhz19b::Poller poller;
virtualHomee* hub = nullptr;
nodeAttributes* co2 = nullptr;
nodeAttributes* temperature = nullptr;
bool running = false;
bool hasReading = false;

void addSensor() {
    // MAC-Adresse erst nach der WLAN-Initialisierung abfragen.
    static virtualHomee homee;
    hub = &homee;
    auto* device = new node(10, CANodeProfileCO2Sensor, "CO2 Sensor");
    co2 = device->AddAttributes(new nodeAttributes(CAAttributeTypeCO2Level));
    co2->setMinimumValue(0);
    co2->setMaximumValue(mhz19b::maxPpm);
    co2->setUnit("ppm");
    temperature = device->AddAttributes(new nodeAttributes(CAAttributeTypeTemperature));
    temperature->setMinimumValue(-40);
    temperature->setMaximumValue(60);
    temperature->setUnit("°C");
    hub->addNode(device);
}

void publish(const mhz19b::Reading& value) {
    Serial.printf("CO2: %u ppm, Sensor: %d °C\n", unsigned(value.ppm), value.temperature);
    co2->setCurrentValue(value.ppm);
    temperature->setCurrentValue(value.temperature);
    hasReading = true;
    if (running) {
        hub->updateAttribute(co2);
        hub->updateAttribute(temperature);
    }
}

void pollSensor(uint32_t now) {
    if (poller.expire(now)) {
        Serial.println("Keine gültige Sensorantwort innerhalb von 2 s.");
    }
    if (poller.start(now)) {
        // Alte Bytes gehören nicht zur neuen Anfrage.
        for (int n = sensor.available(); n > 0; --n) sensor.read();
        sensor.write(mhz19b::request, sizeof(mhz19b::request));
    }
    mhz19b::Reading value;
    for (int n = sensor.available(); n > 0; --n) {
        int byteRead = sensor.read();
        if (byteRead >= 0 && poller.receive(uint8_t(byteRead), value)) publish(value);
    }
}
} // namespace

void setup() {
    Serial.begin(115200);
#if defined(ESP32)
    sensor.begin(9600, SERIAL_8N1, D2, D1);
#else
    sensor.begin(9600);
#endif
    if (sizeof(pSSID) == 1) {
        Serial.println("WLAN nicht konfiguriert. Bitte wlan.ini anlegen und neu bauen.");
        return;
    }
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(pSSID, pWLANPASSWORD);
    addSensor();
    Serial.println("MH-Z19B wärmt auf. Erste Abfrage nach 3 Minuten.");
}

void loop() {
    if (hub == nullptr) {
        delay(1000);
        return;
    }
    const bool online = WiFi.status() == WL_CONNECTED;
    if (!online && running) {
        hub->stop();
        running = false;
    }
    pollSensor(millis());
    // Erst mit echten Messwerten für homee sichtbar werden.
    if (online && hasReading && !running) {
        hub->start();
        running = true;
        Serial.print("homee bereit unter ");
        Serial.println(WiFi.localIP());
    }
    delay(1);
}
