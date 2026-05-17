#pragma once

#include <Arduino.h>
#include "pet.h"

class Audio;

class Input {
public:
    void begin(Pet* pet, Audio* audio);
    void update(uint32_t now);

private:
    bool keyDown(char key) const;

    Pet* pet_ = nullptr;
    Audio* audio_ = nullptr;
};
