#pragma once
#include <stddef.h>
#include <stdint.h>

namespace mhz19b {
constexpr uint8_t request[] = {0xff, 0x01, 0x86, 0, 0, 0, 0, 0, 0x79};
constexpr uint32_t warmupMs = 180000;
constexpr uint32_t intervalMs = 60000;
constexpr uint32_t timeoutMs = 2000;
constexpr uint16_t maxPpm = 5000;

struct Reading {
    uint16_t ppm;
    int temperature;
};

inline bool decode(const uint8_t* data, size_t length, Reading& result) {
    if (length != 9 || data[0] != 0xff || data[1] != 0x86) return false;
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
    bool start(uint32_t now) {
        if (waiting || now - sent < period) return false;
        sent = now;
        period = intervalMs;
        used = 0;
        waiting = true;
        return true;
    }

    bool expire(uint32_t now) {
        if (!waiting || now - sent < timeoutMs) return false;
        waiting = false;
        return true;
    }

    bool receive(uint8_t byte, Reading& result) {
        if (!waiting || (used == 0 && byte != 0xff)) return false;
        buffer[used++] = byte;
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
    uint32_t sent = 0;
    uint32_t period = warmupMs;
    uint8_t buffer[9] = {};
    size_t used = 0;
    bool waiting = false;
};
} // namespace mhz19b
