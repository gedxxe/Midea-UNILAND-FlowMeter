#include "model.hpp"
#include "field_frames.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace gas;
static std::vector<uint8_t> hex(const char *s) {
    std::vector<uint8_t> b;
    while (*s) {
        unsigned x;
        assert(sscanf(s, "%2x", &x) == 1);
        b.push_back(x);
        s += 2;
    }
    return b;
}
static void put(uint16_t *w, float f) {
    uint32_t b;
    memcpy(&b, &f, 4);
    w[0] = b;
    w[1] = b >> 16;
}
int main() {
    uint8_t req[8];
    request(req);
    assert(memcmp(req, hex("01030000000C45CF").data(), 8) == 0);
    State state;
    uint32_t now = 1000;
    for (auto &f : fixtures) {
        auto b = hex(f.hex);
        uint16_t w[COUNT];
        assert(parse(b.data(), b.size(), false, w) == Result::Ok);
        Sample s;
        assert(decode(w, s));
        assert(fabs(s.flow - f.flow) < 1e-6);
        assert(fabs(s.total - f.total) < 1e-6);
        state.accept(s, now, 39);
        assert(state.fresh(now, 1000));
        assert(state.latest.flow == s.flow);
        if (state.seq > 1) {
            assert(state.deltaValid && state.delta >= 0);
        }
        now += 2000;
    }
    assert(state.seq == 14);
    assert(fabs(state.latest.total - 16094.432533264) < 1e-6);
    auto b = hex(fixtures[0].hex);
    uint16_t w[COUNT];
    b[5] ^= 1;
    assert(parse(b.data(), b.size(), false, w) == Result::Crc);
    assert(parse(b.data(), 0, false, w) == Result::Timeout);
    assert(parse(b.data(), b.size(), true, w) == Result::Length);
    assert(fabs(f32(0xE2B3, 0x411F) - 9.992846489) < 1e-5);
    assert(fabs(f32(0x4B7C, 0x41DB) - 27.411857605) < 1e-6);
    state.fail(Result::Timeout, 450);
    assert(!state.fresh(now, 1000));
    assert(!state.deltaValid);
    auto orig = hex(fixtures[0].hex);
    assert(parse(orig.data(), orig.size(), false, w) == Result::Ok);
    put(w + 6, 9.992846f);
    put(w + 8, 160);
    put(w + 10, 99.99f);
    Sample s;
    assert(decode(w, s));
    state.accept(s, now, 39);
    assert(!state.deltaValid);
    assert(fabs(state.latest.flow - 9.992846) < 1e-5);
    put(w + 6, 14.2f);
    put(w + 8, 161);
    put(w + 10, 0.01f);
    assert(decode(w, s));
    state.accept(s, now + 1000, 39);
    assert(fabs(state.latest.flow - 14.2) < 1e-5);
    assert(state.deltaValid && fabs(state.delta - 0.02) < 1e-5);
    assert(gaugeTarget(state.latest.flow, 30) > gaugeTarget(9.992846f, 30));
    assert(gaugeTarget(80, 50) == 1);
    assert(gaugeTarget(-1, 50) == 0);
    assert(!state.fresh(now + 6000, 1000));
    state.pause();
    assert(!state.fresh(now + 1000, 1000));
    State reboot;
    assert(!reboot.fresh(0, 1000));
    put(w + 10, 100);
    assert(!decode(w, s));
    put(w + 10, 0);
    put(w + 6, NAN);
    assert(!decode(w, s));
    printf("PASS 14 actual CRC frames, request, CDAB, composite, 9->14 synthetic, stale, reset, "
           "rollover synthetic\n");
}
