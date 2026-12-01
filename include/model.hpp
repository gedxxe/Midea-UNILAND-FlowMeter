#pragma once
#include <stdint.h>
#include <stddef.h>
#include <cstring>
#include <cmath>
#include <initializer_list>
namespace gas {
constexpr uint8_t ID = 1, FC = 3;
constexpr uint16_t ADDRESS = 0, COUNT = 12;
inline uint16_t crc(const uint8_t *p, size_t n) {
    uint16_t c = 0xffff;
    while (n--) {
        c ^= *p++;
        for (int i = 0; i < 8; i++) {
            c = (c & 1) ? (c >> 1) ^ 0xa001 : c >> 1;
        }
    }
    return c;
}
inline void request(uint8_t (&b)[8]) {
    b[0] = ID;
    b[1] = FC;
    b[2] = 0;
    b[3] = 0;
    b[4] = 0;
    b[5] = COUNT;
    auto c = crc(b, 6);
    b[6] = c;
    b[7] = c >> 8;
}
enum class Result : uint8_t { Ok, Timeout, Length, Crc, Id, Function, Exception, Busy, Decode };
inline const char *name(Result r) {
    switch (r) {
    case Result::Ok:
        return "ok";
    case Result::Timeout:
        return "timeout";
    case Result::Length:
        return "length";
    case Result::Crc:
        return "crc";
    case Result::Id:
        return "wrong_id";
    case Result::Function:
        return "wrong_fc";
    case Result::Exception:
        return "exception";
    case Result::Busy:
        return "bus_busy";
    default:
        return "decode";
    }
}
inline Result parse(const uint8_t *b, size_t n, bool overflow, uint16_t (&w)[COUNT]) {
    if (overflow) {
        return Result::Length;
    }
    if (!n) {
        return Result::Timeout;
    }
    if (n < 5) {
        return Result::Length;
    }
    if (crc(b, n - 2) != (uint16_t(b[n - 1]) << 8 | b[n - 2])) {
        return Result::Crc;
    }
    if (b[0] != ID) {
        return Result::Id;
    }
    if (b[1] == (FC | 0x80) && n == 5) {
        return Result::Exception;
    }
    if (b[1] != FC) {
        return Result::Function;
    }
    if (n != 29 || b[2] != 24) {
        return Result::Length;
    }
    for (unsigned i = 0; i < COUNT; i++) {
        w[i] = uint16_t(b[3 + 2 * i]) << 8 | b[4 + 2 * i];
    }
    return Result::Ok;
}
inline float f32(uint16_t lo, uint16_t hi) {
    static_assert(sizeof(float) == 4, "IEEE float32 required");
    uint32_t b = uint32_t(hi) << 16 | lo;
    float f;
    std::memcpy(&f, &b, 4);
    return f;
}
struct Sample {
    float temperature = 0, pressure = 0, actual = 0, flow = 0, high = 0, low = 0;
    double total = 0;
    uint32_t ms = 0;
    uint16_t words[COUNT] = {};
};
inline bool decode(const uint16_t (&w)[COUNT], Sample &s) {
    Sample a;
    a.temperature = f32(w[0], w[1]);
    a.pressure = f32(w[2], w[3]);
    a.actual = f32(w[4], w[5]);
    a.flow = f32(w[6], w[7]);
    a.high = f32(w[8], w[9]);
    a.low = f32(w[10], w[11]);
    for (float f : {a.temperature, a.pressure, a.actual, a.flow, a.high, a.low}) {
        if (!std::isfinite(f)) {
            return false;
        }
    }
    if (a.high < 0 || a.low < 0 || a.high > 10000000 || a.low >= 100.0f ||
        std::floor(a.high) != a.high) {
        return false;
    }
    a.total = double(a.high) * 100.0 + double(a.low);
    std::memcpy(a.words, w, sizeof a.words);
    s = a;
    return true;
}
struct State {
    Sample latest{};
    bool have = false, running = true, gap = false, counterDrop = false, deltaValid = false;
    double delta = 0;
    uint32_t seq = 0, attempts = 0, failures = 0, consecutive = 0, rtt = 0;
    Result last = Result::Timeout;
    void accept(Sample s, uint32_t now, uint32_t latency) {
        bool prev = have;
        deltaValid = prev && !gap && s.total >= latest.total;
        counterDrop = prev && s.total < latest.total;
        delta = deltaValid ? s.total - latest.total : 0;
        s.ms = now;
        latest = s;
        have = true;
        gap = false;
        last = Result::Ok;
        rtt = latency;
        seq++;
        attempts++;
        consecutive = 0;
    }
    void fail(Result r, uint32_t latency) {
        last = r;
        rtt = latency;
        attempts++;
        failures++;
        consecutive++;
        gap = true;
        deltaValid = false;
    }
    void pause() {
        running = false;
        gap = true;
        deltaValid = false;
    }
    bool fresh(uint32_t now, uint32_t interval) const {
        return running && have && last == Result::Ok &&
               uint32_t(now - latest.ms) <= interval * 3 + 500;
    }
};
inline float gaugeTarget(float v, float max) {
    if (!std::isfinite(v) || !std::isfinite(max) || max <= 0) {
        return 0;
    }
    float f = v / max;
    return f < 0 ? 0 : f > 1 ? 1 : f;
}
} // namespace gas
