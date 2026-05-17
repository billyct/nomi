#include "input.h"
#include "audio.h"
#include "M5Cardputer.h"

void Input::begin(Pet* pet, Audio* audio) {
    pet_ = pet;
    audio_ = audio;
}

bool Input::keyDown(char key) const {
    char upper = key;
    char lower = key;
    if (key >= 'a' && key <= 'z') {
        upper = static_cast<char>(key - 32);
    } else if (key >= 'A' && key <= 'Z') {
        lower = static_cast<char>(key + 32);
    }
    return M5Cardputer.Keyboard.isKeyPressed(upper) ||
           M5Cardputer.Keyboard.isKeyPressed(lower);
}

void Input::update(uint32_t now) {
    if (!pet_ || !M5Cardputer.Keyboard.isChange()) return;

    const bool sleepKey = keyDown('s');
    const bool feedKey = keyDown('f');
    const bool petKey = keyDown('p');
    const bool playKey = keyDown('g');
    const bool cleanKey = keyDown('c');

    if (pet_->sleeping()) {
        if (sleepKey && pet_->toggleSleep(now)) {
            if (audio_) audio_->playWake();
        }
        return;
    }

    if (sleepKey) {
        if (pet_->toggleSleep(now) && audio_) audio_->playSleep();
        return;
    }

    if (feedKey && pet_->feed(now) && audio_) audio_->playFeed();
    if (petKey && pet_->pet(now) && audio_) audio_->playPet();
    if (playKey && pet_->play(now) && audio_) audio_->playPlay();
    if (cleanKey && pet_->clean(now) && audio_) audio_->playClean();
}
