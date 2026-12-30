// Protokoll und Zeitsteuerung für den CO2-Sensor MH-Z19B.
// Kommt ohne Arduino aus und lässt sich deshalb am Rechner testen.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace mhz19b {

// Befehl 0x86 "CO2-Wert lesen": Startbyte, Sensornummer, Befehl,
// fünf ungenutzte Bytes und Prüfsumme.
constexpr uint8_t request[] = {0xff, 0x01, 0x86, 0, 0, 0, 0, 0, 0x79};
constexpr uint32_t warmupMs = 180000;   // Aufwärmzeit bis zur ersten Abfrage
constexpr uint32_t intervalMs = 60000;  // Abstand zwischen zwei Abfragen
constexpr uint32_t timeoutMs = 2000;    // längste Wartezeit auf eine Antwort
constexpr uint16_t maxPpm = 5000;       // Messbereich der Sensorvariante

struct Reading {
    uint16_t ppm;     // CO2-Gehalt
    int temperature;  // interne Sensortemperatur in °C
};

// Prüft eine Antwort und wandelt sie um. Bei einem Fehler bleibt result
// unverändert. Aufbau der neun Bytes:
//   0     Startbyte 0xff
//   1     Befehl 0x86
//   2, 3  CO2 in ppm, höherwertiges Byte zuerst
//   4     Temperatur in °C plus 40
//   5-7   hier nicht ausgewertet
//   8     Prüfsumme
inline bool decode(const uint8_t* data, size_t length, Reading& result) {
    if (length != 9 || data[0] != 0xff || data[1] != 0x86) return false;

    // Die Bytes 1 bis 8 ergeben zusammen 0, wenn die Prüfsumme stimmt.
    uint8_t sum = 0;
    for (size_t i = 1; i < length; ++i) sum += data[i];
    if (sum != 0) return false;

    const uint16_t ppm = (uint16_t(data[2]) << 8) | data[3];
    if (ppm == 0 || ppm > maxPpm) return false;
    result = {ppm, int(data[4]) - 40};
    return true;
}

// Nur eine offene Anfrage. Nach einem fehlerhaften Rahmen bleibt die
// Schnittstelle bis zum Timeout für eine gültige Antwort empfangsbereit.
class Poller {
public:
    // Liefert true, wenn jetzt eine neue Anfrage gesendet werden soll.
    // Die Differenz "now - sent" stimmt auch beim Überlauf von millis().
    bool start(uint32_t now) {
        if (waiting || now - sent < period) return false;
        sent = now;
        period = intervalMs;
        used = 0;
        waiting = true;
        return true;
    }

    // Liefert einmalig true, wenn die offene Anfrage unbeantwortet blieb.
    bool expire(uint32_t now) {
        if (!waiting || now - sent < timeoutMs) return false;
        waiting = false;
        return true;
    }

    // Nimmt ein Byte entgegen. Liefert true, sobald result neue Werte enthält.
    bool receive(uint8_t byte, Reading& result) {
        if (!waiting || (used == 0 && byte != 0xff)) return false;
        buffer[used++] = byte;
        // Folgt kein 0x86, war das kein Antwortbeginn. Ein weiteres 0xff
        // kann selbst wieder ein Startbyte sein.
        if (used == 2 && byte != 0x86) used = byte == 0xff ? 1 : 0;
        if (used != sizeof(buffer)) return false;
        if (decode(buffer, used, result)) {
            waiting = false;
            return true;
        }
        // Ein neuer Rahmen kann in einer abgebrochenen Antwort beginnen.
        size_t next = 1;
        while (next < used) {
            if (buffer[next] == 0xff && (next + 1 == used || buffer[next + 1] == 0x86)) break;
            ++next;
        }
        used -= next;
        for (size_t i = 0; i < used; ++i) buffer[i] = buffer[next + i];
        return false;
    }

private:
    uint32_t sent = 0;           // Zeitpunkt der letzten Anfrage
    uint32_t period = warmupMs;  // Wartezeit bis zur nächsten Anfrage
    uint8_t buffer[9] = {};      // bisher empfangener Teil der Antwort
    size_t used = 0;             // Anzahl gültiger Bytes in buffer
    bool waiting = false;        // Ist eine Anfrage offen?
};

} // namespace mhz19b
