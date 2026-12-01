#include "settings.hpp"
#include <Preferences.h>
#include <cmath>
namespace gas {
const char *pageName(Page p) {
    switch (p) {
    case Page::Gauge:
        return "gauge";
    case Page::Total:
        return "total";
    case Page::Process:
        return "process";
    case Page::Raw:
        return "raw";
    case Page::Health:
        return "health";
    default:
        return "auto";
    }
}
// Single NVS blob, versioned and validated before application. No writes in polling loop.
struct Stored {
    uint32_t magic, interval, logInterval;
    float scale;
    uint8_t page, autorun, oled, reserved;
};
bool readSettings(Settings &s) {
    Preferences n;
    if (!n.begin("gasmon3", true)) {
        return false;
    }
    Stored b{};
    size_t len = n.getBytesLength("profile");
    bool ok = len == sizeof b && n.getBytes("profile", &b, sizeof b) == sizeof b;
    n.end();
    if (!ok || b.magic != 0x47415333 || b.interval < 500 || b.interval > 60000 ||
        b.logInterval < 5000 || b.logInterval > 3600000 || !std::isfinite(b.scale) ||
        b.scale < 0.1f || b.scale > 10000000 || b.page > 5 || b.autorun > 1 || b.oled > 1) {
        return false;
    }
    s.interval = b.interval;
    s.logInterval = b.logInterval;
    s.fullScale = b.scale;
    s.page = Page(b.page);
    s.autorun = b.autorun;
    s.oled = b.oled;
    return true;
}
bool saveSettings(const Settings &s) {
    Stored b{0x47415333,      s.interval,         s.logInterval,   s.fullScale,
             uint8_t(s.page), uint8_t(s.autorun), uint8_t(s.oled), 0};
    Preferences n;
    if (!n.begin("gasmon3", false)) {
        return false;
    }
    bool ok = n.putBytes("profile", &b, sizeof b) == sizeof b;
    n.end();
    return ok;
}
} // namespace gas
