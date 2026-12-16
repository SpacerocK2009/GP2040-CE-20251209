#ifndef _BOOTANIMATIONSTORE_H_
#define _BOOTANIMATIONSTORE_H_

#include <stdint.h>
#include <stddef.h>

#include "BootAnimation.h"

// Boot animations uploaded from the web configurator, kept in a flash region
// of their own just below the settings storage (FlashPROM). One 64 KB slot per
// BootAnimationId:
//
//   slot + 0      header sector (StoredBootAnimationHeader in its first page)
//   slot + 4096   frame data, up to BOOT_ANIMATION_STORE_MAX_BYTES
//
// Frame data is a sequence of { u16 delayMs, u16 size, size bytes } records,
// little endian; each payload is the same XOR + PackBits frame format as the
// built-in animations. The header is written last, after the data has been
// checked, so an interrupted upload leaves the slot empty (built-in is used).

#define BOOT_ANIMATION_STORE_SLOT_SIZE 0x10000u
#define BOOT_ANIMATION_STORE_SECTOR_SIZE 4096u
#define BOOT_ANIMATION_STORE_MAX_BYTES (BOOT_ANIMATION_STORE_SLOT_SIZE - BOOT_ANIMATION_STORE_SECTOR_SIZE)
#define BOOT_ANIMATION_STORE_NAME_LEN 40
#define BOOT_ANIMATION_STORE_MAX_FRAMES 255

struct StoredBootAnimationInfo {
    uint16_t frameCount;
    uint32_t totalMs;
    uint32_t dataLength;
    char name[BOOT_ANIMATION_STORE_NAME_LEN];
};

// A playable animation; owns the frame table when it comes from flash.
class LoadedBootAnimation {
    public:
        LoadedBootAnimation() {}
        ~LoadedBootAnimation() { reset(); }
        LoadedBootAnimation(const LoadedBootAnimation&) = delete;
        LoadedBootAnimation& operator=(const LoadedBootAnimation&) = delete;

        void reset();
        const BootAnimation* get() const { return valid ? &animation : nullptr; }

        BootAnimation animation = { nullptr, 0, 0 };
        BootAnimationFrame* ownedFrames = nullptr;
        bool valid = false;
};

// True when the region does not overlap the firmware image.
bool bootAnimationStoreAvailable();

// Reads a slot's header; false if the slot holds no valid animation.
bool bootAnimationStoreInfo(BootAnimationId id, StoredBootAnimationInfo& info);

// Loads the stored animation for a slot (checks the CRC and every frame).
bool bootAnimationStoreLoad(BootAnimationId id, LoadedBootAnimation& out);

// The animation for an input mode: uploaded one first, then built-in.
bool loadBootAnimationForInputMode(InputMode mode, LoadedBootAnimation& out);

enum BootAnimationStoreResult {
    BOOT_ANIMATION_STORE_OK = 0,
    BOOT_ANIMATION_STORE_ERR_PARAM,        // bad slot, offset or length
    BOOT_ANIMATION_STORE_ERR_UNAVAILABLE,  // firmware overlaps the region
    BOOT_ANIMATION_STORE_ERR_MEMORY,       // out of heap
    BOOT_ANIMATION_STORE_ERR_FLASH,        // flash_safe_execute failed
    BOOT_ANIMATION_STORE_ERR_VERIFY,       // CRC or frame check failed
};

const char* bootAnimationStoreResultName(BootAnimationStoreResult result);

// Upload steps (web configurator, core 0).
BootAnimationStoreResult bootAnimationStoreBegin(BootAnimationId id);  // invalidates the slot
BootAnimationStoreResult bootAnimationStoreWriteChunk(BootAnimationId id, uint32_t offset, const uint8_t* data, size_t length);
BootAnimationStoreResult bootAnimationStoreCommit(BootAnimationId id, uint32_t dataLength, uint32_t crc32, const char* name);
BootAnimationStoreResult bootAnimationStoreClear(BootAnimationId id);

uint32_t bootAnimationCrc32(const uint8_t* data, size_t length);

#endif
