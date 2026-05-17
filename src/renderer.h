#pragma once

#include <Arduino.h>
#include "pet.h"

class Renderer {
public:
    void begin();
    void draw(const Pet& pet, uint32_t now, uint8_t animFrame);

private:
    void drawCornerBars(const Pet& pet, uint32_t now);
    void drawCat(const Pet& pet, uint8_t animFrame);
    void drawHud(const Pet& pet);
    const char* messageText(UiMessage msg) const;
};
