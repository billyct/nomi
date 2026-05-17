#include <Arduino.h>
#include "M5Cardputer.h"
#include "config.h"
#include "pet.h"
#include "simulation.h"
#include "renderer.h"
#include "input.h"
#include "audio.h"

static Pet gPet;
static Simulation gSim;
static Renderer gRenderer;
static Input gInput;
static Audio gAudio;

static uint32_t lastSimMs = 0;
static uint32_t lastDrawMs = 0;
static uint32_t lastAgeMs = 0;
static uint8_t animFrame = 0;

void setup() {
    Serial.begin(115200);
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
    gRenderer.begin();
    gPet.reset();
    gRenderer.invalidate();
    gAudio.begin();
    gSim.begin(&gPet, &gAudio);
    gInput.begin(&gPet, &gAudio);
    randomSeed(esp_random());
    lastSimMs = millis();
    lastDrawMs = millis();
    lastAgeMs = millis();
}

void loop() {
    M5Cardputer.update();
    const uint32_t now = millis();

    gInput.update(now);

    if (now - lastSimMs >= kSimTickMs) {
        lastSimMs = now;
        gSim.tick(now);
#ifdef NOMI_DEBUG
        Serial.printf("h=%d m=%d c=%d hp=%d sick=%d sleep=%d\n", gPet.hunger(),
                      gPet.happiness(), gPet.cleanliness(), gPet.health(), gPet.sick(),
                      gPet.sleeping());
#endif
    }

    if (now - lastAgeMs >= kAgeIntervalMs) {
        lastAgeMs = now;
        gPet.tickAgeMinute();
    }

    if (now - lastDrawMs >= kDrawIntervalMs) {
        lastDrawMs = now;
        animFrame++;
        gRenderer.draw(gPet, now, animFrame);
    }
}
