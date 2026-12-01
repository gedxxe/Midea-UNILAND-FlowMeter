#include "app.hpp"
static gas::App app;
void setup() {
    Serial.begin(115200);
    app.begin();
}
void loop() {
    app.tick();
    delay(1);
}
