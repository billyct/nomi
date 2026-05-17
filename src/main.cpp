#include <Arduino.h>
#include "M5Cardputer.h"
#include "config.h"

void setup() {
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Display.fillScreen(TFT_BLACK);
    M5Cardputer.Display.setCursor(8, 60);
    M5Cardputer.Display.print("Nomi boot OK");
}

void loop() {
    M5Cardputer.update();
    delay(50);
}
