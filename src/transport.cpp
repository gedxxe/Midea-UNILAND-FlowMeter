#include "transport.hpp"
namespace gas {
void Transport::begin() {
    pinMode(DIR, OUTPUT);
    digitalWrite(DIR, LOW);
    bus.setRxBufferSize(512);
    bus.begin(9600, SERIAL_8N1, RX, TX);
}
void Transport::start() {
    if (active()) {
        return;
    }
    n = 0;
    overflow = false;
    started = millis();
    quietUs = micros();
    phase = Quiet;
}
void Transport::cancel() {
    digitalWrite(DIR, LOW);
    phase = Idle;
    n = 0;
    overflow = false;
}
bool Transport::tick(Result &result, Sample &sample, uint32_t &latency) {
    if (phase == Idle) {
        return false;
    }
    if (phase == Quiet) {
        unsigned budget = 256;
        while (bus.available() && budget--) {
            bus.read();
            quietUs = micros();
        }
        if (millis() - started >= 100) {
            result = Result::Busy;
            latency = millis() - started;
            phase = Idle;
            return true;
        }
        if (bus.available() || micros() - quietUs < GAP_US) {
            return false;
        }
        uint8_t b[8];
        request(b);
        digitalWrite(DIR, HIGH);
        delayMicroseconds(30);
        bus.write(b, sizeof b);
        bus.flush();
        digitalWrite(DIR, LOW);
        txMs = millis();
        lastUs = micros();
        phase = Receive;
        return false;
    }
    unsigned budget = 256;
    while (bus.available() && budget--) {
        int c = bus.read();
        if (c >= 0) {
            if (n < sizeof rx) {
                rx[n++] = uint8_t(c);
            } else {
                overflow = true;
            }
            lastUs = micros();
        }
    }
    // Wait for a complete frame AND a quiet gap; do not treat partial frames as valid.
    if ((n && !bus.available() && micros() - lastUs >= GAP_US) || millis() - txMs >= TIMEOUT_MS) {
        uint16_t w[COUNT];
        result = parse(rx, n, overflow || bus.available(), w);
        if (result == Result::Ok && !decode(w, sample)) {
            result = Result::Decode;
        }
        latency = millis() - txMs;
        phase = Idle;
        return true;
    }
    return false;
}
} // namespace gas
