#pragma once

#include <Arduino.h>
#include <M5GFX.h>
#include "pet.h"

class Renderer {
public:
    void begin();
    void invalidate();
    void draw(const Pet& pet, uint32_t now, uint8_t animFrame);

private:
    void drawCornerBars(const Pet& pet, uint32_t now);
    void drawCat(const Pet& pet, uint8_t animFrame);
    void drawHud(const Pet& pet);
    const char* messageText(UiMessage msg) const;
    uint32_t sceneHash(const Pet& pet, uint32_t now, uint8_t animFrame) const;

    lgfx::LGFX_Sprite* canvas_ = nullptr;
    bool canvasReady_ = false;
    uint32_t lastHash_ = 0;
};
