#ifndef _BOOTANIMATION_H_
#define _BOOTANIMATION_H_

#include <stdint.h>
#include <stddef.h>

#include "enums.pb.h"

// Boot (splash) animation for the 128x64 OLED.
//
// Frames are generated from assets/boot-animations/*.gif by
// tools/bootanim/gif2bootanim.py into BootAnimationData.cpp. Each frame is a
// 1024-byte 1-bit image (rows top to bottom, MSB = leftmost pixel, the same
// layout drawSprite() uses), XORed with the previous frame and PackBits-packed.

#define BOOT_ANIMATION_WIDTH 128
#define BOOT_ANIMATION_HEIGHT 64
#define BOOT_ANIMATION_FRAME_BYTES (BOOT_ANIMATION_WIDTH * BOOT_ANIMATION_HEIGHT / 8)

// One slot per GIF. Keep in step with SLOTS in tools/bootanim/gif2bootanim.py.
enum BootAnimationId {
    BOOT_ANIMATION_XINPUT = 0,     // xinput.gif
    BOOT_ANIMATION_PS5,            // ps5.gif: P5General and PS5 modes share it
    BOOT_ANIMATION_SWITCH_PRO,     // switchpro.gif
    BOOT_ANIMATION_DEFAULT,        // default.gif: every other mode (optional)
    BOOT_ANIMATION_COUNT,
};

struct BootAnimationFrame {
    const uint8_t* data;   // XOR delta from the previous frame, PackBits-packed
    uint16_t size;         // packed size in bytes
    uint16_t delayMs;      // how long the frame stays on screen
};

struct BootAnimation {
    const BootAnimationFrame* frames;
    uint16_t frameCount;
    uint32_t totalMs;      // sum of all frame delays
};

// Generated table; an entry is nullptr when that GIF was not provided.
extern const BootAnimation* const bootAnimations[BOOT_ANIMATION_COUNT];

// Which slot an input mode uses.
BootAnimationId bootAnimationIdForInputMode(InputMode mode);

// The built-in (compiled) animation for a slot, or nullptr if there is none.
// At boot an animation uploaded from the web configurator takes precedence;
// see loadBootAnimationForInputMode() in BootAnimationStore.h.
const BootAnimation* getBuiltinBootAnimation(BootAnimationId id);

// Applies one packed frame onto the current image (XOR), in place.
// Returns false if the data is malformed.
bool applyBootAnimationFrame(const BootAnimationFrame& frame, uint8_t* image);

#endif
