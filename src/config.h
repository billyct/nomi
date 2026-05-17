#pragma once

#include <Arduino.h>

// Timing
static constexpr uint32_t kSimTickMs = 1000;
static constexpr uint32_t kDrawIntervalMs = 200;
static constexpr uint32_t kActionCooldownMs = 400;
static constexpr uint32_t kActionFlashMs = 800;
static constexpr uint32_t kMessageDurationMs = 2500;
static constexpr uint32_t kAgeIntervalMs = 60000;

// Sickness
static constexpr int kNeglectThreshold = 25;
static constexpr uint32_t kSickEnterMs = 30000;
static constexpr uint32_t kSickRecoverMs = 10000;
static constexpr int kRecoverStatMin = 40;
static constexpr int kRecoverHealthMin = 60;
static constexpr int kSickHealthCap = 40;

// Actions (awake, healthy)
static constexpr int kFeedHunger = 18;
static constexpr int kFeedHappy = 2;
static constexpr int kPetHappy = 10;
static constexpr int kPlayHappy = 14;
static constexpr int kPlayHappySick = 7;
static constexpr int kPlayHungerCost = 8;
static constexpr int kCleanHappy = 3;

// Audio
static constexpr uint32_t kSickSoundCooldownMs = 15000;
static constexpr bool kAudioEnabled = true;

// Debug: serial stat line every sim tick
// build_flags = -DNOMI_DEBUG
