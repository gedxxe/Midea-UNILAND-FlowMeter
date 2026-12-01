#include "app.hpp"
#include <LittleFS.h>
#include <cassert>
#include <algorithm>
uint64_t fakeUs = 0;
std::deque<int> uartRx;
std::vector<uint8_t> uartTx;
FakeSerial Serial;
TwoWire Wire;
std::vector<std::string> screen;
int clipped = 0;
std::vector<unsigned char> nvs;
std::map<std::string, std::string> files;
FS LittleFS;
using namespace gas;
static bool shown(const char *s) {
    return std::find(screen.begin(), screen.end(), s) != screen.end();
}
static void advance(App &a, int ms) {
    for (int i = 0; i < ms; i++) {
        fakeUs += 1000;
        a.tick();
    }
}
static void cmd(App &a, const char *s) {
    while (*s) {
        Serial.in.push_back(*s++);
    }
    Serial.in.push_back('\n');
    advance(a, 1);
}
static void frame(float flow) {
    uint8_t b[29] = {1, 3, 24};
    float v[] = {34, 290, 6, flow, 160, 94};
    for (int i = 0; i < 6; i++) {
        uint32_t u;
        memcpy(&u, &v[i], 4);
        b[3 + i * 4] = u >> 8;
        b[4 + i * 4] = u;
        b[5 + i * 4] = u >> 24;
        b[6 + i * 4] = u >> 16;
    }
    uint16_t c = crc(b, 27);
    b[27] = c;
    b[28] = c >> 8;
    for (auto x : b) {
        uartRx.push_back(x);
    }
}
static void next(App &a, float v) {
    uartTx.clear();
    for (int i = 0; i < 6000 && uartTx.empty(); i++) {
        advance(a, 1);
    }
    assert(uartTx.size() == 8);
    frame(v);
    advance(a, 150);
}
int main() {
    App a;
    a.begin();
    next(a, 9.992846f);
    assert(shown("9.99"));
    assert(clipped == 0);
    next(a, 14.2f);
    assert(shown("14.20"));
    assert(!shown("9.99"));
    assert(clipped == 0);
    cmd(a, "  gauge   30  ");
    cmd(a, "status");
    assert(Serial.out.find("scale=30") != std::string::npos);
    cmd(a, "gauge 40 a b c d");
    assert(Serial.out.find("ERR too many arguments") != std::string::npos);
    cmd(a, "oled total");
    advance(a, 150);
    assert(shown("16094.0000"));
    assert(clipped == 0);
    for (auto p : {"oled process", "oled raw", "oled health", "oled gauge"}) {
        cmd(a, p);
        advance(a, 150);
        assert(clipped == 0);
    }
    next(a, 17.755f);
    assert(shown("17.75") || shown("17.76"));
    advance(a, 1600);
    assert(shown("--"));
    assert(!shown("17.75") && !shown("17.76"));
    next(a, 14.2f);
    assert(shown("14.20"));
    cmd(a, "save");
    assert(!nvs.empty());
    cmd(a, "stop");
    advance(a, 200);
    assert(shown("PAUSED"));
    assert(shown("--"));
    App b;
    b.begin();
    assert(shown("WAITING FOR METER"));
    next(b, 18.21f);
    assert(shown("18.21"));
    assert(Serial.out.find("settings restored") != std::string::npos);
    assert(files.count("/gas-current.ndjson"));
    puts("PASS application simulation: boot autorun, 9->14->17 live OLED, pages/fit, timeout hides "
         "old value, reconnect, settings restore, no stale boot, log");
}
