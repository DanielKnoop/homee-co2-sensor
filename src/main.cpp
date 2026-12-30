// CO2-Sensor für homee
//
// Liest einen MH-Z19B über UART aus und stellt CO2-Wert und Sensortemperatur
// als virtuellen homee im WLAN bereit. Läuft auf ESP8266 und ESP32.
//
// Ablauf:
//   1. setup() startet Schnittstelle und WLAN und legt das homee-Gerät an.
//   2. loop() fragt den Sensor nach der Aufwärmzeit einmal pro Minute ab.
//   3. Nach dem ersten gültigen Messwert wird der virtuelle homee gestartet.
//
// Verdrahtung und Einrichtung stehen in der README.md.

#include <Arduino.h>
#include <virtualHomee.hpp>               // PlatformIO-Paket danielknoop/homee-api-esp32
#include <virtualHomee/homee_defines.h>   // lesbare Namen für Profile und Attribut-Typen
#include "mhz19b.hpp"                     // Protokoll und Zeitsteuerung des Sensors

#if defined(ESP8266)
#include <SoftwareSerial.h>
#endif

// Die Zugangsdaten kommen als Build-Flags aus der wlan.ini. Ohne diese Datei
// bleiben sie leer und setup() gibt einen Hinweis aus.
#ifndef pSSID
#define pSSID ""
#endif
#ifndef pWLANPASSWORD
#define pWLANPASSWORD ""
#endif

namespace {

// --- Einstellungen ----------------------------------------------------------

// Pins aus Sicht des Boards. TX und RX sind zum Sensor hin gekreuzt.
constexpr uint8_t rxPin = D2;  // an TX des Sensors
constexpr uint8_t txPin = D1;  // an RX des Sensors

constexpr uint32_t monitorBaud = 115200;
constexpr uint32_t sensorBaud = 9600;  // vom MH-Z19B vorgegeben

// Eindeutige Nummer des Geräts innerhalb dieses virtuellen homee.
constexpr int32_t nodeId = 10;

// --- Zustand ----------------------------------------------------------------

#if defined(ESP8266)
// Der einzige vollständige Hardware-UART ist mit dem seriellen Monitor belegt.
SoftwareSerial sensor(rxPin, txPin);
#elif defined(ESP32)
// UART2 ist frei. Die Pins werden in setup() zugeordnet.
HardwareSerial sensor(2);
#endif

mhz19b::Poller poller;

virtualHomee* hub = nullptr;            // bleibt ohne WLAN-Konfiguration leer
nodeAttributes* co2 = nullptr;
nodeAttributes* temperature = nullptr;

bool running = false;     // Ist der virtuelle homee gestartet?
bool hasReading = false;  // Gab es schon einen gültigen Messwert?

// --- homee ------------------------------------------------------------------

// Legt ein Gerät (Node) mit zwei Messwerten (Attributen) an.
void addSensor() {
    // Erst hier erzeugen, weil ohne WLAN-Konfiguration kein virtueller homee nötig
    // ist. Die homee-ID ist die MAC-Adresse des Boards.
    static virtualHomee homee;
    hub = &homee;

    auto* device = new node(nodeId, CANodeProfileCO2Sensor, "CO2 Sensor");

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

// Übernimmt einen Messwert und meldet ihn an verbundene homees.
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

// --- Sensor -----------------------------------------------------------------

// Sendet fällige Anfragen und verarbeitet eingetroffene Bytes. Die Funktion
// wartet nie auf den Sensor, damit die Verbindung zum homee nicht stockt.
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
        const int byteRead = sensor.read();
        if (byteRead >= 0 && poller.receive(uint8_t(byteRead), value)) publish(value);
    }
}

} // namespace

// --- Arduino ----------------------------------------------------------------

void setup() {
    Serial.begin(monitorBaud);
#if defined(ESP32)
    sensor.begin(sensorBaud, SERIAL_8N1, rxPin, txPin);
#else
    sensor.begin(sensorBaud);
#endif

    // Ein leerer Text belegt genau ein Byte, das abschließende Nullzeichen.
    if (sizeof(pSSID) == 1) {
        Serial.println("WLAN nicht konfiguriert. Bitte wlan.ini anlegen und neu bauen.");
        return;
    }

    WiFi.persistent(false);  // Zugangsdaten nicht zusätzlich im Flash ablegen
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(pSSID, pWLANPASSWORD);

    addSensor();
    Serial.println("MH-Z19B wärmt auf. Erste Abfrage nach 3 Minuten.");
}

void loop() {
    // Ohne WLAN-Konfiguration gibt es nichts zu tun.
    if (hub == nullptr) {
        delay(1000);
        return;
    }

    const bool online = WiFi.status() == WL_CONNECTED;

    // Bei WLAN-Verlust den Dienst stoppen. Die Messung läuft weiter.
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

    delay(1);  // Rechenzeit an WLAN und Systemaufgaben abgeben
}
