#include "renderer.h"
#include "M5Cardputer.h"
#include "config.h"

void Renderer::invalidate() { lastHash_ = 0; }

void Renderer::begin() {
    auto& display = M5Cardputer.Display;
    display.setRotation(1);
    display.setTextSize(1);
    if (canvas_ == nullptr) {
        canvas_ = new lgfx::LGFX_Sprite(&display);
    }
    canvas_->setColorDepth(lgfx::rgb565_2Byte);
    canvasReady_ = canvas_->createSprite(display.width(), display.height());
    lastHash_ = 0;
}

uint32_t Renderer::sceneHash(const Pet& pet, uint32_t now, uint8_t animFrame) const {
    uint32_t h = static_cast<uint32_t>(pet.hunger());
    h = h * 31u + static_cast<uint32_t>(pet.happiness());
    h = h * 31u + static_cast<uint32_t>(pet.cleanliness());
    h = h * 31u + static_cast<uint32_t>(pet.health());
    h = h * 31u + static_cast<uint32_t>(pet.sleeping());
    h = h * 31u + static_cast<uint32_t>(pet.sick());
    h = h * 31u + static_cast<uint32_t>(static_cast<uint8_t>(pet.flash()));
    h = h * 31u + static_cast<uint32_t>(static_cast<uint8_t>(pet.message()));
    h = h * 31u + static_cast<uint32_t>(pet.ageMinutes());
    h = h * 31u + static_cast<uint32_t>(animFrame >> 1);
    if (pet.sick()) {
        h = h * 31u + static_cast<uint32_t>((now / 500) % 2);
    }
    return h;
}

const char* Renderer::messageText(UiMessage msg) const {
    switch (msg) {
        case UiMessage::Yum:
            return "Yum!";
        case UiMessage::Purrr:
            return "Purrr~";
        case UiMessage::Yaay:
            return "Yaay!";
        case UiMessage::Sparkle:
            return "Sparkle!";
        case UiMessage::GoodNight:
            return "Good night...";
        case UiMessage::Morning:
            return "Morning!";
        case UiMessage::NotWell:
            return "Not feeling well...";
        case UiMessage::AllBetter:
            return "All better!";
        default:
            return "";
    }
}

void Renderer::drawCornerBars(const Pet& pet, uint32_t now) {
    auto& d = *canvas_;
    const int barH = 36;
    const int barW = 4;

    auto drawVBar = [&](int x, int y, int value, uint16_t color, bool blink) {
        if (blink && (now / 500) % 2) color = TFT_DARKGREY;
        d.drawRect(x, y, barW, barH, TFT_DARKGREY);
        d.fillRect(x + 1, y + 1, barW - 2, barH - 2, TFT_BLACK);
        const int fillH = (value * (barH - 2)) / 100;
        if (fillH > 0) {
            d.fillRect(x + 1, y + barH - 1 - fillH, barW - 2, fillH, color);
        }
    };

    drawVBar(2, 42, pet.hunger(), TFT_ORANGE, false);
    drawVBar(234, 42, pet.happiness(), TFT_MAGENTA, false);
    drawVBar(2, 88, pet.cleanliness(), TFT_CYAN, false);
    drawVBar(234, 88, pet.health(), TFT_GREEN, pet.sick());
}

void Renderer::drawCat(const Pet& pet, uint8_t animFrame) {
    auto& d = *canvas_;
    const int cx = 120;
    const int cy = 58;
    const uint16_t bodyColor = pet.sick() ? TFT_DARKORANGE : TFT_ORANGE;

    const int tailOffset = static_cast<int>(animFrame % 4) - 1;
    d.fillRect(cx + 26 + tailOffset, cy + 8, 8, 4, bodyColor);

    d.fillTriangle(cx - 28, cy - 18, cx - 16, cy - 38, cx - 4, cy - 18, bodyColor);
    d.fillTriangle(cx + 28, cy - 18, cx + 16, cy - 38, cx + 4, cy - 18, bodyColor);
    d.fillCircle(cx, cy, 30, bodyColor);

    if (pet.sleeping()) {
        d.drawLine(cx - 12, cy - 6, cx - 4, cy - 6, TFT_BLACK);
        d.drawLine(cx + 4, cy - 6, cx + 12, cy - 6, TFT_BLACK);
        const int zCount = (animFrame % 3) + 1;
        d.setTextColor(TFT_WHITE, TFT_BLACK);
        d.setCursor(cx - 8, cy - 28);
        for (int i = 0; i < zCount; i++) d.print("z");
    } else if (pet.sick()) {
        d.drawLine(cx - 12, cy - 6, cx - 4, cy - 6, TFT_BLACK);
        d.drawLine(cx + 4, cy - 6, cx + 12, cy - 6, TFT_BLACK);
        d.fillCircle(cx + 22, cy - 22, 2, TFT_CYAN);
    } else {
        d.fillCircle(cx - 11, cy - 5, 3, TFT_BLACK);
        d.fillCircle(cx + 11, cy - 5, 3, TFT_BLACK);
        const bool bigMouth = pet.flash() != ActionFlash::None;
        if (pet.happiness() > 65 || bigMouth) {
            d.drawLine(cx - 8, cy + 14, cx, cy + 20, TFT_BLACK);
            d.drawLine(cx, cy + 20, cx + 8, cy + 14, TFT_BLACK);
        } else if (pet.hunger() < 25) {
            d.drawLine(cx - 6, cy + 16, cx + 6, cy + 16, TFT_BLACK);
        } else {
            d.drawLine(cx - 7, cy + 20, cx, cy + 14, TFT_BLACK);
            d.drawLine(cx, cy + 14, cx + 7, cy + 20, TFT_BLACK);
        }
    }

    d.fillCircle(cx, cy + 4, 3, TFT_PINK);
}

void Renderer::drawHud(const Pet& pet) {
    auto& d = *canvas_;
    d.setTextColor(TFT_WHITE, TFT_BLACK);
    d.setCursor(4, 2);
    d.print("Nomi");

    d.setCursor(200, 2);
    d.printf("%lum", static_cast<unsigned long>(pet.ageMinutes()));

    d.fillRect(4, 126, 232, 8, TFT_BLACK);
    d.setTextColor(TFT_DARKGREY, TFT_BLACK);
    d.setCursor(4, 126);
    const char* msg = messageText(pet.message());
    if (msg[0] != '\0') {
        d.print(msg);
    } else if (pet.sleeping()) {
        d.print("S wake  F/P/G/C off");
    } else {
        d.print("F P G C S");
    }
}

void Renderer::draw(const Pet& pet, uint32_t now, uint8_t animFrame) {
    if (!canvasReady_ || canvas_ == nullptr) return;

    const uint32_t hash = sceneHash(pet, now, animFrame);
    if (hash == lastHash_) return;
    lastHash_ = hash;

    canvas_->fillScreen(TFT_BLACK);
    drawCat(pet, animFrame);
    drawCornerBars(pet, now);
    drawHud(pet);
    canvas_->pushSprite(0, 0);
}
