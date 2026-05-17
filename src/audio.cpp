#include "audio.h"
#include "config.h"
#include "M5Cardputer.h"

void Audio::begin() {
    if (!kAudioEnabled) return;
    M5Cardputer.Speaker.begin();
    M5Cardputer.Speaker.setVolume(255);
}

void Audio::playTone(uint16_t freq, uint32_t ms) {
    if (!kAudioEnabled) return;
    // Cardputer ADV (ES8311) 对中高音更清晰；非阻塞，避免卡住主循环
    const float toneHz = static_cast<float>(freq) * 4.0f;
    M5Cardputer.Speaker.tone(toneHz, ms, 0, false);
}

void Audio::playFeed() { playTone(880, 80); }
void Audio::playPet() { playTone(660, 60); }
void Audio::playPlay() { playTone(988, 100); }
void Audio::playClean() { playTone(1200, 70); }
void Audio::playSleep() { playTone(440, 150); }
void Audio::playWake() { playTone(784, 120); }

void Audio::playSick(uint32_t now) {
    if (now - lastSickSoundMs_ < kSickSoundCooldownMs) return;
    lastSickSoundMs_ = now;
    playTone(220, 150);
    playTone(330, 150);
}

void Audio::playRecovered() {
    playTone(523, 80);
    playTone(659, 80);
}
