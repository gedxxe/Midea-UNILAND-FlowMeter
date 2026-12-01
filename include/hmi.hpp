#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include "model.hpp"
#include "settings.hpp"
namespace gas {
class Hmi {
    Adafruit_SSD1306 oled{128, 64, &Wire, 21};
    bool ready = false, enabled = false;
    uint32_t last = 0, rotate = 0;
    float needle = 0;
    Page lastPage = Page::Gauge;
    bool wasFresh = false;
    void text(int x, int y, const char *t);
    void head(const char *t);
    void foot(const State &st, uint32_t now, bool fresh);
    void gauge(const State &, const Settings &, bool);
    void total(const State &, bool);
    void process(const State &, bool);
    void raw(const State &, bool);
    void health(const State &);

  public:
    void begin();
    void tick(const State &, const Settings &, uint32_t now);
    bool available() const { return ready; }
};
} // namespace gas
