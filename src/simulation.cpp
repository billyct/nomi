#include "simulation.h"
#include "audio.h"
#include "config.h"

static int clampStat(int v) {
    if (v < 0) return 0;
    if (v > 100) return 100;
    return v;
}

void Simulation::begin(Pet* pet, Audio* audio) {
    pet_ = pet;
    audio_ = audio;
    neglectMs_ = 0;
    recoverMs_ = 0;
}

bool Simulation::neglectActive() const {
    return pet_->hunger() < kNeglectThreshold ||
           pet_->happiness() < kNeglectThreshold ||
           pet_->cleanliness() < kNeglectThreshold;
}

void Simulation::applyDecayAwake() {
    int hunger = pet_->hunger() - 1;
    int happy = pet_->happiness() - (pet_->sick() ? 2 : 1);
    int clean = pet_->cleanliness() - 1;
    int health = pet_->health();

    if (pet_->sick()) {
        health = clampStat(health - 1);
    } else if (health > 50) {
        health = clampStat(health + 1);
    }

    pet_->applyStats(hunger, happy, clean, health);
}

void Simulation::applyDecaySleep() {
    int hunger = pet_->hunger();
    int clean = pet_->cleanliness();
    if (random(0, 2) == 0) hunger--;
    if (random(0, 2) == 0) clean--;

    int health = pet_->health();
    if (pet_->sick()) {
        health = clampStat(health + 3);
    } else if (health < 100) {
        health = clampStat(health + 1);
    }

    pet_->applyStats(hunger, pet_->happiness(), clean, health);
}

void Simulation::onSickEntered(uint32_t now) {
    pet_->setSick(true);
    neglectMs_ = 0;
    if (pet_->health() > kSickHealthCap) {
        pet_->setHealth(kSickHealthCap);
    }
    pet_->setMessage(UiMessage::NotWell, now, kMessageDurationMs);
    if (audio_) audio_->playSick(now);
}

void Simulation::onRecovered(uint32_t now) {
    pet_->setSick(false);
    recoverMs_ = 0;
    pet_->setMessage(UiMessage::AllBetter, now, kMessageDurationMs);
    if (audio_) audio_->playRecovered();
}

void Simulation::tick(uint32_t now) {
    if (!pet_) return;

    if (pet_->sleeping()) {
        applyDecaySleep();
    } else {
        applyDecayAwake();
    }

    if (!pet_->sick()) {
        if (neglectActive()) {
            neglectMs_ += kSimTickMs;
            if (neglectMs_ >= kSickEnterMs) {
                onSickEntered(now);
            }
        } else {
            neglectMs_ = 0;
        }
        recoverMs_ = 0;
    } else {
        neglectMs_ = 0;
        if (pet_->hunger() >= kRecoverStatMin &&
            pet_->happiness() >= kRecoverStatMin &&
            pet_->cleanliness() >= kRecoverStatMin &&
            pet_->health() >= kRecoverHealthMin) {
            recoverMs_ += kSimTickMs;
            if (recoverMs_ >= kSickRecoverMs) {
                onRecovered(now);
            }
        } else {
            recoverMs_ = 0;
        }
    }

    pet_->clearFlashIfExpired(now);
    pet_->clearMessageIfExpired(now);
}
