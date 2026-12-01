#pragma once
#include <Arduino.h>
namespace gas {
enum class Page : uint8_t { Gauge, Total, Process, Raw, Health, Auto };
struct Settings {
    uint32_t interval = 1000;
    float fullScale = 50;
    Page page = Page::Gauge;
    bool autorun = true;
    bool oled = true;
    uint32_t logInterval = 10000;
};
const char *pageName(Page p);
bool readSettings(Settings &s);
bool saveSettings(const Settings &s);
} // namespace gas
