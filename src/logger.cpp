#include "logger.hpp"
#include <LittleFS.h>
#include <esp_system.h>
namespace gas {
static constexpr size_t LIMIT = 128 * 1024;
void sampleLine(char *b, size_t n, const State &s, uint32_t session) {
    const auto &x = s.latest;
    char delta[32];
    if (s.deltaValid) {
        snprintf(delta, sizeof delta, "%.6f", s.delta);
    } else {
        snprintf(delta, sizeof delta, "null");
    }
    snprintf(b, n,
             "{\"event\":\"sample\",\"session\":\"%08lx\",\"seq\":%lu,\"ms\":%lu,\"flow_std\":%.6f,"
             "\"total_std\":%.6f,\"actual_flow\":%.6f,\"temperature\":%.6f,\"pressure\":%.6f,"
             "\"high\":%.0f,\"low\":%.6f,\"delta\":%s,\"counter_drop\":%s,\"rtt_ms\":%lu,\"raw\":[%"
             "u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u]}",
             (unsigned long)session, (unsigned long)s.seq, (unsigned long)x.ms, double(x.flow),
             x.total, double(x.actual), double(x.temperature), double(x.pressure), double(x.high),
             double(x.low), delta, s.counterDrop ? "true" : "false", (unsigned long)s.rtt,
             unsigned(x.words[0]), unsigned(x.words[1]), unsigned(x.words[2]), unsigned(x.words[3]),
             unsigned(x.words[4]), unsigned(x.words[5]), unsigned(x.words[6]), unsigned(x.words[7]),
             unsigned(x.words[8]), unsigned(x.words[9]), unsigned(x.words[10]),
             unsigned(x.words[11]));
}
void Logger::begin() {
    session = esp_random();
    mounted = LittleFS.begin(false);
    Serial.printf("LittleFS: %s; session=%08lx\n",
                  mounted ? "ready" : "not mounted (no automatic format)", (unsigned long)session);
}
bool Logger::append(const char *line) {
    if (!mounted) {
        return false;
    }
    auto f = LittleFS.open("/gas-current.ndjson", FILE_APPEND);
    if (!f) {
        return false;
    }
    if (f.size() + strlen(line) + 1 > LIMIT) {
        f.close();
        if (LittleFS.exists("/gas-prev.ndjson") && !LittleFS.remove("/gas-prev.ndjson")) {
            return false;
        }
        if (!LittleFS.rename("/gas-current.ndjson", "/gas-prev.ndjson")) {
            return false;
        }
        f = LittleFS.open("/gas-current.ndjson", FILE_APPEND);
        if (!f) {
            return false;
        }
    }
    size_t a = f.print(line), b = f.print('\n');
    f.close();
    return a == strlen(line) && b == 1;
}
void Logger::sample(const State &s, uint32_t period) {
    if (!mounted) {
        return;
    }
    if (written && s.latest.ms - last < period && !s.counterDrop) {
        return;
    }
    char b[768];
    sampleLine(b, sizeof b, s, session);
    if (!append(b)) {
        Serial.println("WARN log write failed");
    }
    last = s.latest.ms;
    written = true;
}
void Logger::event(const State &s) {
    char b[200];
    snprintf(b, sizeof b,
             "{\"event\":\"read_error\",\"session\":\"%08lx\",\"ms\":%lu,\"status\":\"%s\","
             "\"consecutive\":%lu}",
             (unsigned long)session, (unsigned long)millis(), name(s.last),
             (unsigned long)s.consecutive);
    if (mounted && !append(b)) {
        Serial.println("WARN log write failed");
    }
}
void Logger::exportLog() {
    if (!mounted) {
        Serial.println("LittleFS unavailable");
        return;
    }
    Serial.println("BEGIN NDJSON");
    for (const char *p : {"/gas-prev.ndjson", "/gas-current.ndjson"}) {
        auto f = LittleFS.open(p, FILE_READ);
        if (f) {
            uint8_t b[256];
            while (f.available()) {
                size_t n = f.read(b, sizeof b);
                if (!n) {
                    break;
                }
                Serial.write(b, n);
                delay(1);
            }
            f.close();
        }
    }
    Serial.println("END NDJSON");
}
void Logger::info() {
    if (mounted) {
        Serial.printf("LittleFS %lu/%lu bytes, gas logs max 256KiB\n",
                      (unsigned long)LittleFS.usedBytes(), (unsigned long)LittleFS.totalBytes());
    } else {
        Serial.println("LittleFS unavailable");
    }
}
bool Logger::format() {
    LittleFS.end();
    mounted = false;
    if (!LittleFS.format()) {
        return false;
    }
    mounted = LittleFS.begin(false);
    written = false;
    return mounted;
}
bool Logger::clear() {
    if (!mounted) {
        return false;
    }
    bool ok = true;
    for (const char *p : {"/gas-prev.ndjson", "/gas-current.ndjson"}) {
        if (LittleFS.exists(p) && !LittleFS.remove(p)) {
            ok = false;
        }
    }
    written = false;
    return ok;
}
} // namespace gas
