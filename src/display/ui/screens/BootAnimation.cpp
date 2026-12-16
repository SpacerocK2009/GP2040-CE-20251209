#include "BootAnimation.h"

BootAnimationId bootAnimationIdForInputMode(InputMode mode) {
    switch (mode) {
        case INPUT_MODE_XINPUT:
            return BOOT_ANIMATION_XINPUT;

        // PlayStation 5: P5General (dongle) and PS5 share one animation.
        // When native PS5 support arrives upstream as a new InputMode,
        // add its case here and it will use ps5.gif as well.
        case INPUT_MODE_P5GENERAL:
        case INPUT_MODE_PS5:
            return BOOT_ANIMATION_PS5;

        case INPUT_MODE_SWITCH_PRO:
            return BOOT_ANIMATION_SWITCH_PRO;

        default:
            return BOOT_ANIMATION_DEFAULT;
    }
}

const BootAnimation* getBuiltinBootAnimation(BootAnimationId id) {
    if ((unsigned)id >= BOOT_ANIMATION_COUNT) {
        return nullptr;
    }
    const BootAnimation* animation = bootAnimations[id];
    if (animation == nullptr || animation->frameCount == 0 || animation->frames == nullptr) {
        return nullptr;
    }
    return animation;
}

bool applyBootAnimationFrame(const BootAnimationFrame& frame, uint8_t* image) {
    const uint8_t* in = frame.data;
    const uint8_t* end = frame.data + frame.size;
    size_t out = 0;

    while (out < BOOT_ANIMATION_FRAME_BYTES && in < end) {
        uint8_t control = *in++;
        if (control < 128) {
            // control + 1 literal bytes
            size_t count = control + 1;
            if (count > (size_t)(end - in) || out + count > BOOT_ANIMATION_FRAME_BYTES) {
                return false;
            }
            for (size_t i = 0; i < count; i++) {
                image[out++] ^= *in++;
            }
        } else if (control > 128) {
            // one byte repeated 257 - control times
            size_t count = 257 - control;
            if (in >= end || out + count > BOOT_ANIMATION_FRAME_BYTES) {
                return false;
            }
            uint8_t value = *in++;
            if (value != 0) {
                for (size_t i = 0; i < count; i++) {
                    image[out + i] ^= value;
                }
            }
            out += count;
        }
        // control == 128 is a no-op in PackBits
    }
    return out == BOOT_ANIMATION_FRAME_BYTES;
}
