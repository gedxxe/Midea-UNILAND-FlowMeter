#pragma once
#include <Arduino.h>
#include "model.hpp"
namespace gas {
class Transport {
    HardwareSerial bus{1};
    enum Phase { Idle, Quiet, Receive } phase = Idle;
    uint32_t started = 0, quietUs = 0, txMs = 0, lastUs = 0;
    uint8_t rx[256] = {};
    size_t n = 0;
    bool overflow = false;

  public:
    static constexpr int TX = 4, RX = 5, DIR = 6;
    static constexpr uint32_t GAP_US = 4011, TIMEOUT_MS = 450;
    void begin();
    bool active() const { return phase != Idle; }
    void start();
    void cancel();
    bool tick(Result &result, Sample &sample, uint32_t &latency);
    uint8_t exception() const { return n >= 3 ? rx[2] : 0; }
    const uint8_t *raw() const { return rx; }
    size_t rawSize() const { return n; }
};
} // namespace gas
