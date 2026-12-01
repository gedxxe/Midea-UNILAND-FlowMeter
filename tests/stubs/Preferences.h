#pragma once
#include <vector>
#include <cstring>
extern std::vector<unsigned char> nvs;
struct Preferences {
    bool begin(const char *, bool) { return true; }
    size_t getBytesLength(const char *) { return nvs.size(); }
    size_t getBytes(const char *, void *p, size_t n) {
        if (n != nvs.size()) {
            return 0;
        }
        memcpy(p, nvs.data(), n);
        return n;
    }
    size_t putBytes(const char *, const void *p, size_t n) {
        nvs.assign((const unsigned char *)p, (const unsigned char *)p + n);
        return n;
    }
    void end() {}
};
