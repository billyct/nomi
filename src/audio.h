#pragma once

#include <Arduino.h>

class Audio {
public:
    void begin();
    void playFeed();
    void playPet();
    void playPlay();
    void playClean();
    void playSleep();
    void playWake();
    void playSick(uint32_t now);
    void playRecovered();

private:
    void playTone(uint16_t freq, uint32_t ms);

    uint32_t lastSickSoundMs_ = 0;
};
