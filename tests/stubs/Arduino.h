#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <deque>
#include <vector>
#include <cstdarg>
#define OUTPUT 1
#define LOW 0
#define HIGH 1
#define SERIAL_8N1 0
extern uint64_t fakeUs;
inline uint32_t millis() { return fakeUs / 1000; }
inline uint32_t micros() { return fakeUs; }
inline void delay(unsigned v) { fakeUs += v * 1000; }
inline void delayMicroseconds(unsigned v) { fakeUs += v; }
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
extern std::deque<int> uartRx;
extern std::vector<uint8_t> uartTx;
struct HardwareSerial {
    HardwareSerial(int) {}
    void setRxBufferSize(size_t) {}
    void begin(int, int, int, int) {}
    int available() { return uartRx.size(); }
    int read() {
        int b = uartRx.front();
        uartRx.pop_front();
        return b;
    }
    size_t write(const uint8_t *p, size_t n) {
        uartTx.assign(p, p + n);
        return n;
    }
    void flush() { fakeUs += 8400; }
};
struct FakeSerial {
    std::deque<int> in;
    std::string out;
    void begin(int) {}
    int available() { return in.size(); }
    int read() {
        int c = in.front();
        in.pop_front();
        return c;
    }
    void print(const char *s) { out += s; }
    void println(const char *s = "") {
        out += s;
        out += '\n';
    }
    int printf(const char *f, ...) {
        char b[4096];
        va_list v;
        va_start(v, f);
        int n = vsnprintf(b, sizeof b, f, v);
        va_end(v);
        out += b;
        return n;
    }
    size_t write(const uint8_t *b, size_t n) {
        out.append((const char *)b, n);
        return n;
    }
};
extern FakeSerial Serial;
