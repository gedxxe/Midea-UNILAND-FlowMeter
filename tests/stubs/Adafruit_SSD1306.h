#pragma once
#include "Wire.h"
#include <string>
#include <vector>
#include <cassert>
#define SSD1306_WHITE 1
#define SSD1306_BLACK 0
#define SSD1306_SWITCHCAPVCC 2
#define SSD1306_DISPLAYON 0xaf
#define SSD1306_DISPLAYOFF 0xae
extern std::vector<std::string> screen;
extern int clipped;
struct Adafruit_SSD1306 {
    int x = 0, y = 0, size = 1;
    Adafruit_SSD1306(int, int, TwoWire *, int) {}
    bool begin(int, int, bool, bool) { return true; }
    void setTextSize(int s) { size = s; }
    void setTextColor(int) {}
    void setTextWrap(bool) {}
    void setCursor(int a, int b) {
        x = a;
        y = b;
    }
    void print(const char *s) {
        screen.emplace_back(s);
        if (x + int(std::string(s).size()) * 6 * size > 128 || y + 8 * size > 64) {
            clipped++;
        }
    }
    void fillRect(int, int, int, int, int) {}
    void clearDisplay() {
        screen.clear();
        clipped = 0;
    }
    void display() {}
    void drawLine(int a, int b, int c, int d, int) {
        assert(a >= 0 && a < 128 && c >= 0 && c < 128 && b >= 0 && b < 64 && d >= 0 && d < 64);
    }
    void fillCircle(int, int, int, int) {}
    void drawFastHLine(int, int, int, int) {}
    void ssd1306_command(int) {}
};
