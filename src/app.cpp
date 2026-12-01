#include "app.hpp"
#include <cstdlib>
#include <cstring>
#include <cerrno>
namespace gas {
static bool number(const char *t, long &v) {
    if (!t) {
        return false;
    }
    char *e;
    errno = 0;
    v = strtol(t, &e, 10);
    return !errno && e != t && !*e;
}
static bool real(const char *t, float &v) {
    if (!t) {
        return false;
    }
    char *e;
    errno = 0;
    v = strtof(t, &e);
    return !errno && e != t && !*e && std::isfinite(v);
}
void App::begin() {
    bool restored = readSettings(cfg);
    bus.begin();
    state.running = cfg.autorun;
    log.begin();
    hmi.begin();
    Serial.printf("GasFlowMonitor v3.0.0 | fixed field profile | %s | %s\n",
                  restored ? "settings restored" : "factory settings",
                  state.running ? "AUTO LIVE" : "PAUSED");
    report();
    help();
    due = millis();
}
void App::pause() {
    if (bus.active()) {
        bus.cancel();
    }
    oneShot = false;
    state.pause();
    due = millis() + Transport::TIMEOUT_MS;
    Serial.println("PAUSED (RAM only); use autorun off + save to persist.");
}
void App::start() {
    if (!state.running) {
        state.running = true;
        state.gap = true;
        state.deltaValid = false;
        state.last = Result::Timeout; /* do not render a prior sample as live */
    }
    oneShot = false;
    Serial.println("LIVE polling enabled");
}
void App::complete(Result r, Sample &s, uint32_t latency) {
    if (r == Result::Ok) {
        bool recovered = state.consecutive > 0;
        state.accept(s, millis(), latency);
        char b[768];
        sampleLine(b, sizeof b, state, log.id());
        if (verbose) {
            Serial.println(b);
        }
        if (recovered) {
            Serial.println("LINK RECOVERED");
        }
        log.sample(state, cfg.logInterval);
    } else {
        state.fail(r, latency);
        Serial.printf("READ ERROR %s | consecutive=%lu | last good is NOT live", name(r),
                      (unsigned long)state.consecutive);
        if (r == Result::Exception) {
            Serial.printf(" | code=%u", unsigned(bus.exception()));
        }
        Serial.print(" | rx=");
        for (size_t i = 0; i < bus.rawSize(); i++) {
            Serial.printf("%02X", unsigned(bus.raw()[i]));
        }
        Serial.println();
        if (state.consecutive == 1 || state.consecutive % 10 == 0) {
            log.event(state);
        }
    }
    uint32_t wait = cfg.interval;
    if (state.consecutive >= 3 && wait < 5000) {
        wait = 5000;
    }
    due = millis() + wait;
    oneShot = false;
}
void App::tick() {
    if (!bus.active()) {
        serial();
    }
    Result r;
    Sample s;
    uint32_t latency = 0;
    if (bus.tick(r, s, latency)) {
        complete(r, s, latency); // OLED and flash are never updated while waiting for RTU bytes
    }
    if (!bus.active()) {
        uint32_t now = millis();
        hmi.tick(state, cfg, now);
        if ((state.running || oneShot) && int32_t(now - due) >= 0) {
            bus.start();
        }
    }
}
void App::serial() {
    unsigned budget = 128;
    while (Serial.available() && budget--) {
        int ch = Serial.read();
        if (ch == '!') {
            pause();
            used = 0;
            discard = false;
            continue;
        }
        if (ch == '\r' || ch == '\n') {
            if (used && !discard) {
                line[used] = 0;
                command(line);
            }
            used = 0;
            discard = false;
        } else if (ch == 8 || ch == 127) {
            if (used) {
                used--;
            }
        } else if (ch >= 32 && ch <= 126 && !discard) {
            if (used < sizeof line - 1) {
                line[used++] = char(ch);
            } else {
                discard = true;
                Serial.println("ERR line too long");
            }
        }
    }
}
void App::help() {
    Serial.println(R"HELP(
start / stop / !          resume or pause live acquisition
watch flow_std SECONDS    compatibility alias, 1..60 seconds
interval MS               polling gap 500..60000 ms
poll                      one fresh full-block request (works paused)
oled gauge|total|process|raw|compare|health|auto|on|off
gauge MAX                 gauge full scale 0.1..10000000 Nm3/h
status / stats            live state, readings, errors, freshness
report                    fixed register profile JSON
raw                       last good words (historical if stale)
serial on|off             enable/disable per-sample NDJSON
loginterval SECONDS       flash sample period 5..3600 seconds
export / info             export gas logs / storage info
autorun on|off            next-boot polling preference (save to persist)
save                      persist settings (not meter values)
clear YES                 delete gas logs only (paused)
fsinit YES                format entire LittleFS (paused; destructive)
help                      show commands
)HELP");
}
void App::status() {
    Serial.printf("%s | fresh=%s | good=%lu/%lu | failures=%lu | RTT=%lu ms | interval=%lu ms | "
                  "OLED=%s | page=%s | scale=%.3g | autorun=%s\n",
                  state.running ? "RUNNING" : "PAUSED",
                  state.fresh(millis(), cfg.interval) ? "yes" : "no", (unsigned long)state.seq,
                  (unsigned long)state.attempts, (unsigned long)state.failures,
                  (unsigned long)state.rtt, (unsigned long)cfg.interval,
                  hmi.available() ? "detected" : "unavailable", pageName(cfg.page),
                  double(cfg.fullScale), cfg.autorun ? "on" : "off");
    if (state.have) {
        char b[768];
        sampleLine(b, sizeof b, state, log.id());
        Serial.println("LAST GOOD SAMPLE (check fresh flag above):");
        Serial.println(b);
    }
}
void App::report() {
    Serial.println(
        R"JSON({"event":"profile","firmware":"3.0.0","slave_id":1,"baud":9600,"framing":"8N1","fc":3,"address_basis":"zero_based_pdu","start":0,"count":12,"type":"float32","order":"CDAB","temperature":0,"pressure":2,"actual_flow":4,"flow_std":6,"total_high":8,"total_low":10,"total_formula":"100*high+low","total_type":"float64","standard_temperature_C":20,"standard_pressure_kPa":101.325,"status":"field_identified","rollover_verified":false})JSON");
}
void App::command(char *text) {
    constexpr int maxArgs = 5;
    constexpr char separators[] = " \t";
    char *a[maxArgs] = {};
    int n = 0;
    char *cursor = text + strspn(text, separators);
    while (*cursor) {
        if (n == maxArgs) {
            Serial.println("ERR too many arguments");
            return;
        }
        a[n++] = cursor;
        cursor += strcspn(cursor, separators);
        if (*cursor) {
            *cursor++ = '\0';
            cursor += strspn(cursor, separators);
        }
    }
    if (!n) {
        return;
    }
    auto is = [&](const char *x) { return strcmp(a[0], x) == 0; };
    auto arg = [&](int i, const char *x) { return i < n && strcmp(a[i], x) == 0; };
    long v;
    float f;
    if (is("help") && n == 1) {
        help();
    } else if (is("start") && n == 1) {
        start();
    } else if (is("stop") && n == 1) {
        pause();
    } else if (is("watch") && n == 3 && arg(1, "flow_std") && number(a[2], v) && v >= 1 &&
               v <= 60) {
        cfg.interval = v * 1000;
        start();
    } else if (is("interval") && n == 2 && number(a[1], v) && v >= 500 && v <= 60000) {
        cfg.interval = v;
        Serial.println("Polling gap updated");
    } else if (is("gauge") && n == 2 && real(a[1], f) && f >= 0.1f && f <= 10000000) {
        cfg.fullScale = f;
        Serial.println("Gauge scale updated; live polling unchanged");
    } else if (is("oled") && n == 2) {
        if (arg(1, "on") || arg(1, "off")) {
            cfg.oled = arg(1, "on");
        } else {
            bool found = false;
            for (int i = 0; i < 6; i++) {
                if (arg(1, pageName(Page(i)))) {
                    cfg.page = Page(i);
                    found = true;
                }
            }
            if (arg(1, "compare")) {
                cfg.page = Page::Raw;
                found = true;
            }
            if (!found) {
                Serial.println("ERR OLED page");
                return;
            }
            cfg.oled = true;
        }
        Serial.println("OLED updated; live polling unchanged");
    } else if ((is("stats") || is("status")) && n == 1) {
        status();
    } else if (is("report") && n == 1) {
        report();
    } else if (is("raw") && n == 1) {
        if (!state.have) {
            Serial.println("No good sample");
        } else {
            Serial.printf("Raw last good; fresh=%s\n",
                          state.fresh(millis(), cfg.interval) ? "yes" : "no");
            for (unsigned i = 0; i < COUNT; i++) {
                Serial.printf("0x%04X = %u (0x%04X)\n", i, unsigned(state.latest.words[i]),
                              unsigned(state.latest.words[i]));
            }
        }
    } else if (is("poll") && n == 1) {
        if (!bus.active()) {
            oneShot = !state.running; /* preserve cancel quarantine while paused */
            if (state.running) {
                due = millis();
            }
        }
        Serial.println("Fresh full-block read requested");
    } else if (is("serial") && n == 2 && (arg(1, "on") || arg(1, "off"))) {
        verbose = arg(1, "on");
        Serial.println("Serial sample streaming updated");
    } else if (is("loginterval") && n == 2 && number(a[1], v) && v >= 5 && v <= 3600) {
        cfg.logInterval = v * 1000;
        Serial.println("Flash log interval updated");
    } else if (is("autorun") && n == 2 && (arg(1, "on") || arg(1, "off"))) {
        cfg.autorun = arg(1, "on");
        Serial.println("Boot preference changed; save to persist");
    } else if (is("save") && n == 1) {
        if (bus.active()) {
            Serial.println("BUSY; retry save between reads");
            return;
        }
        Serial.println(saveSettings(cfg) ? "Saved to NVS" : "ERR NVS write failed");
    } else if (is("info") && n == 1) {
        if (bus.active()) {
            Serial.println("BUSY; retry info between reads");
            return;
        }
        log.info();
    } else if (is("export") && n == 1) {
        if (state.running || bus.active()) {
            Serial.println("Stop before export; start afterwards");
            return;
        }
        log.exportLog();
    } else if ((is("clear") || is("fsinit")) && n == 2 && arg(1, "YES")) {
        if (state.running || bus.active()) {
            Serial.println("Stop before storage maintenance");
            return;
        }
        Serial.println((is("clear") ? log.clear() : log.format()) ? "Storage operation OK"
                                                                  : "Storage operation failed");
    } else {
        Serial.println("ERR unsupported command. Fixed map is built in. Type help.");
    }
}
} // namespace gas
