#pragma once

#include <Arduino.h>
#include "pet.h"

class Audio;

class Simulation {
public:
    void begin(Pet* pet, Audio* audio);

    void tick(uint32_t now);

private:
    bool neglectActive() const;
    void applyDecayAwake();
    void applyDecaySleep();
    void onSickEntered(uint32_t now);
    void onRecovered(uint32_t now);

    Pet* pet_ = nullptr;
    Audio* audio_ = nullptr;
    uint32_t neglectMs_ = 0;
    uint32_t recoverMs_ = 0;
};
