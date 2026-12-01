#pragma once
#include "transport.hpp"
#include "settings.hpp"
#include "hmi.hpp"
#include "logger.hpp"
namespace gas {
class App {
    Transport bus;
    Settings cfg;
    State state;
    Hmi hmi;
    Logger log;
    uint32_t due = 0;
    bool oneShot = false, verbose = true;
    char line[160] = {};
    size_t used = 0;
    bool discard = false;
    void serial();
    void command(char *);
    void complete(Result, Sample &, uint32_t);
    void status();
    void report();
    void pause();
    void start();
    void help();

  public:
    void begin();
    void tick();
};
} // namespace gas
