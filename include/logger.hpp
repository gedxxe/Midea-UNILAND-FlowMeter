#pragma once
#include <Arduino.h>
#include "model.hpp"
namespace gas {
class Logger {
    bool mounted = false;
    uint32_t session = 0, last = 0;
    bool written = false;

  public:
    void begin();
    void sample(const State &, uint32_t period);
    void event(const State &);
    void exportLog();
    void info();
    bool format();
    bool clear();
    bool append(const char *line);
    uint32_t id() const { return session; }
};
void sampleLine(char *b, size_t n, const State &s, uint32_t session);
} // namespace gas
