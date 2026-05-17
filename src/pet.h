#pragma once

#include <Arduino.h>

enum class ActionFlash : uint8_t {
    None,
    Fed,
    Petted,
    Played,
    Cleaned,
};

enum class UiMessage : uint8_t {
    None,
    Yum,
    Purrr,
    Yaay,
    Sparkle,
    GoodNight,
    Morning,
    NotWell,
    AllBetter,
};

class Pet {
public:
    void reset();

    bool feed(uint32_t now);
    bool pet(uint32_t now);
    bool play(uint32_t now);
    bool clean(uint32_t now);
    bool toggleSleep(uint32_t now);

    bool sleeping() const { return sleeping_; }
    bool sick() const { return sick_; }
    void setSick(bool v) { sick_ = v; }

    int hunger() const { return hunger_; }
    int happiness() const { return happiness_; }
    int cleanliness() const { return cleanliness_; }
    int health() const { return health_; }
    uint32_t ageMinutes() const { return ageMinutes_; }
    void tickAgeMinute() { ageMinutes_++; }

    void applyStats(int hunger, int happiness, int cleanliness, int health);
    void setHealth(int v);

    ActionFlash flash() const { return flash_; }
    UiMessage message() const { return message_; }

    void setMessage(UiMessage msg, uint32_t now, uint32_t durationMs);
    void clearFlashIfExpired(uint32_t now);
    void clearMessageIfExpired(uint32_t now);

    bool canAct(uint32_t now) const;
    void markAction(uint32_t now);

private:
    static int clamp(int v);
    void setFlash(ActionFlash f, uint32_t now);

    int hunger_ = 80;
    int happiness_ = 75;
    int cleanliness_ = 90;
    int health_ = 100;
    uint32_t ageMinutes_ = 0;

    bool sleeping_ = false;
    bool sick_ = false;

    ActionFlash flash_ = ActionFlash::None;
    uint32_t flashUntilMs_ = 0;
    UiMessage message_ = UiMessage::None;
    uint32_t messageUntilMs_ = 0;
    uint32_t lastActionMs_ = 0;
};
