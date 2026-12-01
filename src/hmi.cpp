#include "hmi.hpp"
#include <cstdio>
#include <cmath>
namespace gas {
void Hmi::text(int x, int y, const char *t) {
    oled.setCursor(x, y);
    oled.print(t);
}
void Hmi::head(const char *t) {
    oled.fillRect(0, 0, 128, 10, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
    text(2, 1, t);
    oled.setTextColor(SSD1306_WHITE);
}
void Hmi::begin() {
    pinMode(36, OUTPUT);
    digitalWrite(36, LOW);
    delay(50);
    pinMode(21, OUTPUT);
    digitalWrite(21, LOW);
    delay(10);
    digitalWrite(21, HIGH);
    delay(10);
    Wire.begin(17, 18);
    Wire.setTimeOut(25);
    Wire.beginTransmission(0x3c);
    if (Wire.endTransmission() != 0) {
        Serial.println("OLED not detected; monitoring continues.");
        return;
    }
    ready = oled.begin(SSD1306_SWITCHCAPVCC, 0x3c, false, false);
    enabled = ready;
    if (ready) {
        oled.setTextSize(1);
        oled.setTextWrap(false);
        oled.setTextColor(SSD1306_WHITE);
        oled.clearDisplay();
        head("GAS MONITOR v3");
        text(1, 22, "WAITING FOR METER");
        oled.display();
    }
}
void Hmi::foot(const State &st, uint32_t now, bool fresh) {
    char b[32];
    if (!st.running) {
        snprintf(b, sizeof b, "PAUSED");
    } else if (!fresh) {
        snprintf(b, sizeof b, "STALE / %s", st.have ? name(st.last) : "NO DATA");
    } else if (st.counterDrop) {
        snprintf(b, sizeof b, "COUNTER DROP");
    } else {
        snprintf(b, sizeof b, "LIVE %lums  #%lu", (unsigned long)(now - st.latest.ms),
                 (unsigned long)st.seq);
    }
    oled.drawFastHLine(0, 54, 128, SSD1306_WHITE);
    text(1, 56, b);
}
void Hmi::gauge(const State &st, const Settings &cfg, bool fresh) {
    head("GAS / STANDARD FLOW");
    const int cx = 31, cy = 44;
    constexpr float pi = 3.14159265358979323846f;
    for (int i = 0; i <= 10; i++) {
        float a = pi * (1 + i / 10.0f);
        int r = i % 5 == 0 ? 19 : 22;
        oled.drawLine(cx + lroundf(26 * cosf(a)), cy + lroundf(26 * sinf(a)),
                      cx + lroundf(r * cosf(a)), cy + lroundf(r * sinf(a)), SSD1306_WHITE);
    }
    char b[24];
    float target = fresh ? gaugeTarget(st.latest.flow, cfg.fullScale) : 0;
    if (fresh) {
        needle += (target - needle) * 0.35f;
        float a = pi * (1 + needle);
        oled.drawLine(cx, cy, cx + lroundf(19 * cosf(a)), cy + lroundf(19 * sinf(a)),
                      SSD1306_WHITE);
        oled.fillCircle(cx, cy, 2, SSD1306_WHITE);
    } else {
        needle = 0;
    }
    text(4, 46, "0");
    snprintf(b, sizeof b, "%.3g", double(cfg.fullScale));
    text(29, 46, b);
    if (fresh) {
        snprintf(b, sizeof b, "%.2f", double(st.latest.flow));
        if (strlen(b) > 5) {
            snprintf(b, sizeof b, "%.5g", double(st.latest.flow));
        }
        if (strlen(b) <= 5) {
            oled.setTextSize(2);
            text(64, 17, b);
            oled.setTextSize(1);
        } else {
            text(64, 20, b);
        }
        text(64, 37, "Nm3/h");
        if (st.latest.flow > cfg.fullScale || st.latest.flow < 0) {
            text(64, 46, "OVER/UNDER");
        }
    } else {
        oled.setTextSize(2);
        text(64, 17, "--");
        oled.setTextSize(1);
        text(64, 37, "Nm3/h");
    }
}
void Hmi::total(const State &st, bool fresh) {
    head("GAS / TOTAL");
    char b[32];
    if (fresh) {
        snprintf(b, sizeof b, "%.4f", st.latest.total);
    } else {
        snprintf(b, sizeof b, "--");
    }
    if (strlen(b) <= 10) {
        oled.setTextSize(2);
        text(1, 16, b);
        oled.setTextSize(1);
    } else {
        text(1, 19, b);
    }
    text(100, 34, "Nm3");
    if (fresh && st.deltaValid) {
        snprintf(b, sizeof b, "Delta %.4f Nm3", st.delta);
    } else {
        snprintf(b, sizeof b, "Delta --");
    }
    text(1, 44, b);
}
void Hmi::process(const State &st, bool fresh) {
    head("GAS / PROCESS");
    char b[32];
    if (fresh) {
        snprintf(b, sizeof b, "T    %.2f C", double(st.latest.temperature));
        text(1, 15, b);
        snprintf(b, sizeof b, "P    %.2f kPa", double(st.latest.pressure));
        text(1, 28, b);
        snprintf(b, sizeof b, "ACT  %.3f m3/h", double(st.latest.actual));
        text(1, 41, b);
    } else {
        text(1, 15, "T    -- C");
        text(1, 28, "P    -- kPa");
        text(1, 41, "ACT  -- m3/h");
    }
}
void Hmi::raw(const State &st, bool fresh) {
    head("RAW / STD FLOW");
    char b[32];
    if (fresh) {
        snprintf(b, sizeof b, "0006:%04X 0007:%04X", unsigned(st.latest.words[6]),
                 unsigned(st.latest.words[7]));
        text(1, 15, b);
        text(1, 28, "Float32 CDAB x1");
        snprintf(b, sizeof b, "DEC %.5g Nm3/h", double(st.latest.flow));
        text(1, 41, b);
    } else {
        text(1, 15, "NO FRESH REGISTERS");
        text(1, 28, "Float32 CDAB x1");
    }
}
void Hmi::health(const State &st) {
    head("RS485 / HEALTH");
    char b[32];
    text(1, 14, "ID1 9600 8N1 FC03");
    snprintf(b, sizeof b, "OK %lu/%lu", (unsigned long)st.seq, (unsigned long)st.attempts);
    text(1, 25, b);
    snprintf(b, sizeof b, "ERR %lu  RTT %lu", (unsigned long)st.failures, (unsigned long)st.rtt);
    text(1, 36, b);
}
void Hmi::tick(const State &st, const Settings &cfg, uint32_t now) {
    if (!ready) {
        return;
    }
    if (enabled != cfg.oled) {
        enabled = cfg.oled;
        oled.ssd1306_command(enabled ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF);
        if (enabled) {
            last = now - 100;
        }
    }
    if (!enabled) {
        return;
    }
    bool fresh = st.fresh(now, cfg.interval);
    if (lastPage != cfg.page) {
        rotate = now;
        lastPage = cfg.page;
        last = now - 100;
    }
    if (now - last < 100 && fresh == wasFresh) {
        return;
    }
    last = now;
    wasFresh = fresh;
    Page p = cfg.page;
    if (p == Page::Auto) {
        p = Page((now - rotate) / 4000 % 5);
    }
    oled.clearDisplay();
    oled.setTextSize(1);
    switch (p) {
    case Page::Gauge:
        gauge(st, cfg, fresh);
        break;
    case Page::Total:
        total(st, fresh);
        break;
    case Page::Process:
        process(st, fresh);
        break;
    case Page::Raw:
        raw(st, fresh);
        break;
    default:
        health(st);
        break;
    }
    foot(st, now, fresh);
    oled.display();
}
} // namespace gas
