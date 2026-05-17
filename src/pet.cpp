#include "pet.h"
#include "config.h"

int Pet::clamp(int v) {
    if (v < 0) return 0;
    if (v > 100) return 100;
    return v;
}

void Pet::reset() {
    hunger_ = 80;
    happiness_ = 75;
    cleanliness_ = 90;
    health_ = 100;
    ageMinutes_ = 0;
    sleeping_ = false;
    sick_ = false;
    flash_ = ActionFlash::None;
    message_ = UiMessage::None;
    flashUntilMs_ = 0;
    messageUntilMs_ = 0;
    lastActionMs_ = 0;
}

bool Pet::canAct(uint32_t now) const {
    return now - lastActionMs_ >= kActionCooldownMs;
}

void Pet::markAction(uint32_t now) { lastActionMs_ = now; }

void Pet::setFlash(ActionFlash f, uint32_t now) {
    flash_ = f;
    flashUntilMs_ = now + kActionFlashMs;
}

void Pet::setMessage(UiMessage msg, uint32_t now, uint32_t durationMs) {
    message_ = msg;
    messageUntilMs_ = now + durationMs;
}

void Pet::clearFlashIfExpired(uint32_t now) {
    if (flash_ != ActionFlash::None && now >= flashUntilMs_) {
        flash_ = ActionFlash::None;
    }
}

void Pet::clearMessageIfExpired(uint32_t now) {
    if (message_ != UiMessage::None && now >= messageUntilMs_) {
        message_ = UiMessage::None;
    }
}

void Pet::applyStats(int hunger, int happiness, int cleanliness, int health) {
    hunger_ = clamp(hunger);
    happiness_ = clamp(happiness);
    cleanliness_ = clamp(cleanliness);
    health_ = clamp(health);
}

void Pet::setHealth(int v) { health_ = clamp(v); }

bool Pet::feed(uint32_t now) {
    if (sleeping_ || !canAct(now)) return false;
    hunger_ = clamp(hunger_ + kFeedHunger);
    happiness_ = clamp(happiness_ + kFeedHappy);
    setFlash(ActionFlash::Fed, now);
    setMessage(UiMessage::Yum, now, kMessageDurationMs);
    markAction(now);
    return true;
}

bool Pet::pet(uint32_t now) {
    if (sleeping_ || !canAct(now)) return false;
    happiness_ = clamp(happiness_ + kPetHappy);
    setFlash(ActionFlash::Petted, now);
    setMessage(UiMessage::Purrr, now, kMessageDurationMs);
    markAction(now);
    return true;
}

bool Pet::play(uint32_t now) {
    if (sleeping_ || !canAct(now)) return false;
    const int happyGain = sick_ ? kPlayHappySick : kPlayHappy;
    happiness_ = clamp(happiness_ + happyGain);
    hunger_ = clamp(hunger_ - kPlayHungerCost);
    setFlash(ActionFlash::Played, now);
    setMessage(UiMessage::Yaay, now, kMessageDurationMs);
    markAction(now);
    return true;
}

bool Pet::clean(uint32_t now) {
    if (sleeping_ || !canAct(now)) return false;
    cleanliness_ = 100;
    happiness_ = clamp(happiness_ + kCleanHappy);
    setFlash(ActionFlash::Cleaned, now);
    setMessage(UiMessage::Sparkle, now, kMessageDurationMs);
    markAction(now);
    return true;
}

bool Pet::toggleSleep(uint32_t now) {
    if (!canAct(now)) return false;
    sleeping_ = !sleeping_;
    markAction(now);
    if (sleeping_) {
        setMessage(UiMessage::GoodNight, now, kMessageDurationMs);
    } else {
        setMessage(UiMessage::Morning, now, kMessageDurationMs);
    }
    return true;
}
