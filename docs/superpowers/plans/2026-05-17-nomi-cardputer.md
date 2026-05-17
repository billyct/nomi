# Nomi Cardputer ADV v1 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Ship session-based Tamagotchi-style pet firmware for M5Stack Cardputer ADV with four stats, sickness/recovery, sleep mode, procedural cat rendering, and SFX.

**Architecture:** Lightweight C++ modules (`Pet`, `Simulation`, `Renderer`, `Input`, `Audio`) orchestrated from `main.cpp`. Constants in `config.h`. No NVS in v1.

**Tech Stack:** PlatformIO, Arduino, ESP32-S3, M5Cardputer / M5Unified / M5GFX

**Spec:** `docs/superpowers/specs/2026-05-17-nomi-cardputer-design.md`

---

## File map

| File | Responsibility |
|------|----------------|
| `platformio.ini` | Board, USB CDC, lib deps |
| `.gitignore` | `.pio/`, `.vscode/` |
| `src/config.h` | All tunable thresholds |
| `src/pet.h` / `pet.cpp` | Stats, sick/sleep, actions, flash/message |
| `src/simulation.h` / `simulation.cpp` | 1s tick decay, sick enter/recover timers |
| `src/renderer.h` / `renderer.cpp` | Procedural cat, corner bars, HUD text |
| `src/input.h` / `input.cpp` | Edge-triggered keys → Pet + Audio |
| `src/audio.h` / `audio.cpp` | `M5.Speaker` tones, sick cooldown |
| `src/main.cpp` | `setup` / `loop` scheduling |
| `README.md` | Flash, keys, download mode |

**Verification note (embedded):** No host unit-test harness in v1. Each task uses `pio run` (compile gate) plus optional `NOMI_DEBUG` serial checks and device manual steps from spec §5.2.

---

### Task 1: PlatformIO skeleton

**Files:**
- Create: `platformio.ini`
- Create: `.gitignore`
- Create: `src/config.h`
- Create: `src/main.cpp` (blink-style placeholder)

- [ ] **Step 1: Create `platformio.ini`**

```ini
; Nomi — M5Stack Cardputer / Cardputer ADV
; https://docs.m5stack.com/en/core/Cardputer-Adv

[env:m5stack-cardputer]
platform = espressif32@6.7.0
board = esp32-s3-devkitc-1
framework = arduino
upload_speed = 1500000
monitor_speed = 115200
build_flags =
    -DESP32S3
    -DARDUINO_USB_CDC_ON_BOOT=1
    -DARDUINO_USB_MODE=1
lib_deps =
    m5stack/M5Cardputer@^1.1.0
    m5stack/M5Unified@^0.2.2
    m5stack/M5GFX@^0.2.2
```

- [ ] **Step 2: Create `.gitignore`**

```
.pio
.vscode/.browse*
.vscode/c_cpp_properties.json
.vscode/launch.json
.vscode/ipch
```

- [ ] **Step 3: Create `src/config.h`**

```cpp
#pragma once

#include <Arduino.h>

// Timing
static constexpr uint32_t kSimTickMs = 1000;
static constexpr uint32_t kDrawIntervalMs = 250;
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
```

- [ ] **Step 4: Create minimal `src/main.cpp`**

```cpp
#include <Arduino.h>
#include "M5Cardputer.h"
#include "config.h"

void setup() {
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Display.fillScreen(TFT_BLACK);
    M5Cardputer.Display.setCursor(8, 60);
    M5Cardputer.Display.print("Nomi boot OK");
}

void loop() {
    M5Cardputer.update();
    delay(50);
}
```

- [ ] **Step 5: Compile**

Run from repo root:

```bash
cd /Users/billyct/Projects/nomi
pio run -e m5stack-cardputer
```

Expected: `SUCCESS`; RAM/Flash summary printed. First run downloads libs (needs network).

- [ ] **Step 6: Commit**

```bash
git add platformio.ini .gitignore src/config.h src/main.cpp
git commit -m "chore: add PlatformIO skeleton for Cardputer ADV"
```

---

### Task 2: Pet model

**Files:**
- Create: `src/pet.h`
- Create: `src/pet.cpp`

- [ ] **Step 1: Create `src/pet.h`**

```cpp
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

    void feed();
    void pet();
    void play();
    void clean();
    void toggleSleep();

    bool sleeping() const { return sleeping_; }
    bool sick() const { return sick_; }
    void setSick(bool v) { sick_ = v; }

    int hunger() const { return hunger_; }
    int happiness() const { return happiness_; }
    int cleanliness() const { return cleanliness_; }
    int health() const { return health_; }
    uint32_t ageMinutes() const { return ageMinutes_; }
    void tickAgeMinute() { ageMinutes_++; }

    ActionFlash flash() const { return flash_; }
    UiMessage message() const { return message_; }
    uint32_t messageUntilMs() const { return messageUntilMs_; }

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
```

- [ ] **Step 2: Create `src/pet.cpp`**

```cpp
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

void Pet::feed() {
    if (sleeping_) return;
    hunger_ = clamp(hunger_ + kFeedHunger);
    happiness_ = clamp(happiness_ + kFeedHappy);
}

void Pet::pet() {
    if (sleeping_) return;
    happiness_ = clamp(happiness_ + kPetHappy);
}

void Pet::play() {
    if (sleeping_) return;
    const int happyGain = sick_ ? kPlayHappySick : kPlayHappy;
    happiness_ = clamp(happiness_ + happyGain);
    hunger_ = clamp(hunger_ - kPlayHungerCost);
}

void Pet::clean() {
    if (sleeping_) return;
    cleanliness_ = 100;
    happiness_ = clamp(happiness_ + kCleanHappy);
}

void Pet::toggleSleep() {
    sleeping_ = !sleeping_;
}
```

- [ ] **Step 3: Compile**

```bash
pio run -e m5stack-cardputer
```

Expected: SUCCESS (pet files not linked yet — OK). After Task 7 they link.

- [ ] **Step 4: Commit**

```bash
git add src/pet.h src/pet.cpp
git commit -m "feat: add Pet stats and action model"
```

---

### Task 3: Simulation tick

**Files:**
- Create: `src/simulation.h`
- Create: `src/simulation.cpp`
- Modify: `src/main.cpp` — wire sim + debug serial

- [ ] **Step 1: Create `src/simulation.h`**

```cpp
#pragma once

#include <Arduino.h>
#include "pet.h"

class Simulation {
public:
    void begin(Pet* pet) { pet_ = pet; }

    void tick(uint32_t now);
    void onSickEntered(uint32_t now);
    void onRecovered(uint32_t now);

private:
    bool neglectActive() const;
    void applyDecayAwake();
    void applyDecaySleep();

    Pet* pet_ = nullptr;
    uint32_t neglectMs_ = 0;
    uint32_t recoverMs_ = 0;
};
```

- [ ] **Step 2: Create `src/simulation.cpp`**

```cpp
#include "simulation.h"
#include "config.h"

static int clamp(int v) {
    if (v < 0) return 0;
    if (v > 100) return 100;
    return v;
}

bool Simulation::neglectActive() const {
    return pet_->hunger() < kNeglectThreshold ||
           pet_->happiness() < kNeglectThreshold ||
           pet_->cleanliness() < kNeglectThreshold;
}

void Simulation::applyDecayAwake() {
    pet_->setSick(pet_->sick()); // keep flag; mutate via timers below

    int hunger = pet_->hunger() - 1;
    int happy = pet_->happiness() - (pet_->sick() ? 2 : 1);
    int clean = pet_->cleanliness() - 1;
    int health = pet_->health();

    if (pet_->sick()) {
        health = clamp(health - 1);
    } else if (health > 50) {
        health = clamp(health + 1);
    }

    // Use friend accessors — implement via public setters on Pet:
    // ADD to pet.h/cpp before compiling this task:
    //   void applyStats(int hunger, int happy, int clean, int health);
}

void Simulation::applyDecaySleep() {
    const bool dropHunger = (random(0, 2) == 0);
    const bool dropClean = (random(0, 2) == 0);
    int hunger = pet_->hunger() - (dropHunger ? 1 : 0);
    int clean = pet_->cleanliness() - (dropClean ? 1 : 0);
    int health = pet_->health();

    if (pet_->sick()) {
        health = clamp(health + 3);
    } else if (health < 100) {
        health = clamp(health + 1);
    }
    // happy unchanged while sleeping
}

void Simulation::tick(uint32_t now) {
    (void)now;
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

void Simulation::onSickEntered(uint32_t now) {
    pet_->setSick(true);
    neglectMs_ = 0;
    if (pet_->health() > kSickHealthCap) {
        // requires Pet::setHealth(int)
    }
    pet_->setMessage(UiMessage::NotWell, now, kMessageDurationMs);
}

void Simulation::onRecovered(uint32_t now) {
    pet_->setSick(false);
    recoverMs_ = 0;
    pet_->setMessage(UiMessage::AllBetter, now, kMessageDurationMs);
}
```

- [ ] **Step 3: Extend `Pet` with stat writers (required by simulation)**

Add to `pet.h` public section:

```cpp
    void applyStats(int hunger, int happiness, int cleanliness, int health);
    void setHealth(int v) { health_ = clamp(v); }
```

Add to `pet.cpp`:

```cpp
void Pet::applyStats(int hunger, int happiness, int cleanliness, int health) {
    hunger_ = clamp(hunger);
    happiness_ = clamp(happiness);
    cleanliness_ = clamp(cleanliness);
    health_ = clamp(health);
}
```

Update `simulation.cpp` `applyDecayAwake` / `applyDecaySleep` to read four ints, decay, then call `pet_->applyStats(...)`.

Full `applyDecayAwake` body:

```cpp
void Simulation::applyDecayAwake() {
    int hunger = pet_->hunger() - 1;
    int happy = pet_->happiness() - (pet_->sick() ? 2 : 1);
    int clean = pet_->cleanliness() - 1;
    int health = pet_->health();
    if (pet_->sick()) {
        health = clamp(health - 1);
    } else if (health > 50) {
        health = clamp(health + 1);
    }
    pet_->applyStats(hunger, happy, clean, health);
}
```

Full `applyDecaySleep` body:

```cpp
void Simulation::applyDecaySleep() {
    int hunger = pet_->hunger();
    int clean = pet_->cleanliness();
    if (random(0, 2) == 0) hunger--;
    if (random(0, 2) == 0) clean--;
    int health = pet_->health();
    if (pet_->sick()) {
        health = clamp(health + 3);
    } else if (health < 100) {
        health = clamp(health + 1);
    }
    pet_->applyStats(hunger, pet_->happiness(), clean, health);
}
```

`onSickEntered`:

```cpp
void Simulation::onSickEntered(uint32_t now) {
    pet_->setSick(true);
    neglectMs_ = 0;
    if (pet_->health() > kSickHealthCap) {
        pet_->setHealth(kSickHealthCap);
    }
    pet_->setMessage(UiMessage::NotWell, now, kMessageDurationMs);
}
```

- [ ] **Step 4: Temporary `main.cpp` for debug**

```cpp
#include <Arduino.h>
#include "M5Cardputer.h"
#include "config.h"
#include "pet.h"
#include "simulation.h"

static Pet gPet;
static Simulation gSim;
static uint32_t lastSimMs = 0;

void setup() {
    Serial.begin(115200);
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
    gPet.reset();
    gSim.begin(&gPet);
}

void loop() {
    M5Cardputer.update();
    const uint32_t now = millis();
    if (now - lastSimMs >= kSimTickMs) {
        lastSimMs = now;
        gSim.tick(now);
#ifdef NOMI_DEBUG
        Serial.printf("h=%d m=%d c=%d hp=%d sick=%d sleep=%d\n",
                      gPet.hunger(), gPet.happiness(), gPet.cleanliness(),
                      gPet.health(), gPet.sick(), gPet.sleeping());
#endif
    }
}
```

- [ ] **Step 5: Compile with debug flag**

```bash
pio run -e m5stack-cardputer -D NOMI_DEBUG
```

Expected: SUCCESS.

Optional upload + monitor: stats should decrement ~1/s.

- [ ] **Step 6: Commit**

```bash
git add src/pet.h src/pet.cpp src/simulation.h src/simulation.cpp src/main.cpp
git commit -m "feat: add simulation tick with sick/recovery timers"
```

---

### Task 4: Renderer

**Files:**
- Create: `src/renderer.h`
- Create: `src/renderer.cpp`
- Modify: `src/main.cpp` — call `Renderer::draw`

- [ ] **Step 1: Create `src/renderer.h`**

```cpp
#pragma once

#include "pet.h"

class Renderer {
public:
    void begin();
    void draw(const Pet& pet, uint32_t now, uint8_t animFrame);

private:
    void drawCornerBars(const Pet& pet, uint32_t now);
    void drawCat(const Pet& pet, uint8_t animFrame);
    void drawHud(const Pet& pet);
    const char* messageText(UiMessage msg) const;
};
```

- [ ] **Step 2: Create `src/renderer.cpp`**

Implement:

- `begin()`: `M5Cardputer.Display.setRotation(1); setTextSize(1);`
- `drawCornerBars`: vertical bars at (2,40), (232,40), (2,90), (232,90) — height 36, width 4; colors orange/pink/cyan/green; health bar blinks red when `pet.sick() && (now/500)%2`
- `drawCat`: center `(120, 58)`; orange triangles ears + `fillCircle` face; eyes/mouth branches for `sleeping`, `sick`, `flash`, default happy; tail `fillRect` x offset `(animFrame % 4) - 1` mapped to -2..+1
- `drawHud`: top-left `Nomi`, top-right `ageMinutes` + `m`; bottom line `messageText` if active else hint `F P G C` / `S wake`

`messageText` switch:

```cpp
const char* Renderer::messageText(UiMessage msg) const {
    switch (msg) {
        case UiMessage::Yum: return "Yum!";
        case UiMessage::Purrr: return "Purrr~";
        case UiMessage::Yaay: return "Yaay!";
        case UiMessage::Sparkle: return "Sparkle!";
        case UiMessage::GoodNight: return "Good night...";
        case UiMessage::Morning: return "Morning!";
        case UiMessage::NotWell: return "Not feeling well...";
        case UiMessage::AllBetter: return "All better!";
        default: return "";
    }
}
```

Sick visuals: face color `TFT_DARKORANGE` instead of `TFT_ORANGE`; `drawLine` eyes; small `fillCircle` sweat at `(cx+20, cy-20)`.

Sleep: `print("Zzz")` cycling `'z'` count from `animFrame % 3 + 1`.

- [ ] **Step 3: Update `main.cpp` loop**

```cpp
#include "renderer.h"

static Renderer gRenderer;
static uint32_t lastDrawMs = 0;
static uint8_t animFrame = 0;

// in setup after begin:
gRenderer.begin();

// in loop after sim tick:
if (now - lastDrawMs >= kDrawIntervalMs) {
    lastDrawMs = now;
    animFrame++;
    gRenderer.draw(gPet, now, animFrame);
}
```

- [ ] **Step 4: Compile and upload**

```bash
pio run -e m5stack-cardputer
pio run -e m5stack-cardputer -t upload --upload-port /dev/cu.usbmodem2101
```

Expected: Screen shows cat + corner bars + title. Port path may differ — use `pio device list`.

- [ ] **Step 5: Commit**

```bash
git add src/renderer.h src/renderer.cpp src/main.cpp
git commit -m "feat: add procedural cat renderer and HUD"
```

---

### Task 5: Input

**Files:**
- Create: `src/input.h`
- Create: `src/input.cpp`
- Modify: `src/pet.cpp` — actions set flash/message when called from Input wrapper

- [ ] **Step 1: Add action side-effects to `Pet`**

Change `feed/pet/play/clean/toggleSleep` to accept `(uint32_t now)` and set flash + message:

```cpp
void Pet::feed(uint32_t now) {
    if (sleeping_ || !canAct(now)) return;
    feed(); // inline stats
    setFlash(ActionFlash::Fed, now);
    setMessage(UiMessage::Yum, now, kMessageDurationMs);
    markAction(now);
}
```

Refactor: private `applyFeed()` for stats; public `feed(uint32_t now)` orchestrates. Same pattern for pet/play/clean.

`toggleSleep(uint32_t now)`:

```cpp
void Pet::toggleSleep(uint32_t now) {
    if (!canAct(now)) return;
    sleeping_ = !sleeping_;
    markAction(now);
    if (sleeping_) {
        setMessage(UiMessage::GoodNight, now, kMessageDurationMs);
    } else {
        setMessage(UiMessage::Morning, now, kMessageDurationMs);
    }
}
```

- [ ] **Step 2: Create `src/input.h` / `input.cpp`**

```cpp
#pragma once
#include "pet.h"

class Audio; // forward

class Input {
public:
    void begin(Pet* pet, Audio* audio);
    void update(uint32_t now);

private:
    bool edgePressed(char key) const;

    Pet* pet_ = nullptr;
    Audio* audio_ = nullptr;
    uint32_t lastKeys_ = 0;
};
```

`update` logic:

1. If `!M5Cardputer.Keyboard.isChange()` return
2. For each of `F,P,G,C,S` (check upper/lower): if pressed now and not in `lastKeys_` mask → dispatch
3. Sleeping: only `S` calls `pet_->toggleSleep(now)` + `audio_->wake()` or sleep tone; ignore others
4. Awake: map to `pet_->feed(now)` etc.; call `audio_->playFeed()` etc. after successful act (Pet returns `bool didAct` or check `canAct` before)

Add to each `Pet::feed(uint32_t now)` return `bool` — true if action executed.

- [ ] **Step 3: Wire in `main.cpp`**

```cpp
#include "input.h"
#include "audio.h"

static Audio gAudio;
static Input gInput;

// setup:
gAudio.begin();
gInput.begin(&gPet, &gAudio);

// loop after update():
gInput.update(now);
```

- [ ] **Step 4: Device test — keys**

| Action | Expected |
|--------|----------|
| F | Hunger bar up, `Yum!` |
| S | Sleep Zzz, bottom hint changes |
| F while sleep | No change |
| S again | Wake, `Morning!` |

- [ ] **Step 5: Commit**

```bash
git add src/input.h src/input.cpp src/pet.h src/pet.cpp src/main.cpp
git commit -m "feat: add keyboard input with edge detect and cooldown"
```

---

### Task 6: Audio

**Files:**
- Create: `src/audio.h`
- Create: `src/audio.cpp`

- [ ] **Step 1: Create `src/audio.h`**

```cpp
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
    void tone(uint16_t freq, uint32_t ms);
    void gliss(uint16_t f0, uint16_t f1, uint32_t ms);

    uint32_t lastSickSoundMs_ = 0;
};
```

- [ ] **Step 2: Create `src/audio.cpp`**

```cpp
#include "audio.h"
#include "config.h"
#include <M5Unified.h>

void Audio::begin() {
    if (!kAudioEnabled) return;
    auto cfg = M5.config();
    (void)cfg;
    M5.begin();
    M5.Speaker.setVolume(128);
}

void Audio::tone(uint16_t freq, uint32_t ms) {
    if (!kAudioEnabled) return;
    M5.Speaker.tone(freq, ms);
    delay(ms);
    M5.Speaker.stop();
}

void Audio::playFeed() { tone(880, 80); }
void Audio::playPet() { tone(660, 60); }
void Audio::playPlay() { tone(988, 100); }
void Audio::playClean() { tone(1200, 70); }
void Audio::playSleep() { tone(440, 150); }
void Audio::playWake() { tone(784, 120); }

void Audio::playSick(uint32_t now) {
    if (now - lastSickSoundMs_ < kSickSoundCooldownMs) return;
    lastSickSoundMs_ = now;
    tone(220, 150);
    tone(330, 150);
}

void Audio::playRecovered() {
    tone(523, 80);
    tone(659, 80);
}
```

Hook `Simulation::onSickEntered` / `onRecovered` via callbacks or pass `Audio*` into `Simulation::begin(Pet*, Audio*)` to call `playSick` / `playRecovered`.

- [ ] **Step 3: Compile + on-device audio smoke test**

Verify speaker clicks on F/P; sick sound only once per 15s when neglect triggers.

- [ ] **Step 4: Commit**

```bash
git add src/audio.h src/audio.cpp src/simulation.cpp src/main.cpp
git commit -m "feat: add event sound effects via M5 Speaker"
```

---

### Task 7: Integration polish

**Files:**
- Modify: `src/main.cpp` — final loop
- Modify: `src/pet.h` — finalize public API

- [ ] **Step 1: Final `main.cpp`**

```cpp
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
    gAudio.begin();
    gPet.reset();
    gSim.begin(&gPet, &gAudio);
    gInput.begin(&gPet, &gAudio);
    randomSeed(esp_random());
}

void loop() {
    M5Cardputer.update();
    const uint32_t now = millis();

    gInput.update(now);

    if (now - lastSimMs >= kSimTickMs) {
        lastSimMs = now;
        gSim.tick(now);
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
```

- [ ] **Step 2: Full spec manual test pass**

Run checklist from spec §5.2 (6 scenarios). Document any threshold tweaks in `config.h` only.

- [ ] **Step 3: Confirm no NVS**

```bash
rg "Preferences|NVS|nvs_" src/
```

Expected: no matches.

- [ ] **Step 4: Commit**

```bash
git add src/
git commit -m "feat: integrate Nomi v1 game loop"
```

---

### Task 8: README and release

**Files:**
- Create: `README.md`

- [ ] **Step 1: Write `README.md`**

Include (Chinese OK, match nomi-1 style):

- Hardware: USB data cable, power switch, download mode (OFF + hold G0 + plug USB)
- Dev: PlatformIO, open repo, `pio run -t upload`, `pio device monitor`
- Key table F/P/G/C/S
- Sick/sleep behavior summary
- Troubleshooting table (no port, black screen, keys dead)
- Explicit: v1 no save; roadmap v0.2+

- [ ] **Step 2: Final build**

```bash
pio run -e m5stack-cardputer
```

Expected: SUCCESS.

- [ ] **Step 3: Commit**

```bash
git add README.md
git commit -m "docs: add flash and gameplay README for Nomi v1"
```

---

## Spec coverage checklist

| Spec requirement | Task |
|------------------|------|
| Four stats, no energy | Task 2 |
| Sick / recover | Task 3 |
| Sleep mode decay | Task 3 |
| Procedural cat + corner bars | Task 4 |
| Keys F/P/G/C/S | Task 5 |
| SFX | Task 6 |
| No NVS | Task 7 step 3 |
| README / flash guide | Task 8 |
| Action flash + messages | Task 5 (Pet) |
| Session age display | Task 4 HUD + Task 7 age tick |

## Self-review notes

- `Simulation` needs `Audio*` for sick/recover sounds — added in Task 6.
- `Pet` actions need `uint32_t now` overloads — Task 5 refactors.
- `M5.begin()` in Audio may double-init with `M5Cardputer.begin` — if speaker silent, use `M5Cardputer.Speaker` instead (document in README troubleshooting).
- Upload port `/dev/cu.usbmodem2101` is example; always run `pio device list`.
