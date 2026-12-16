#include "BootAnimationStore.h"

#include <string.h>
#include <new>
#include <string>

#include "FlashPROM.h"
#include "hardware/flash.h"
#include "pico/flash.h"

#define BOOT_ANIMATION_STORE_MAGIC 0x41425047u // "GPBA"
#define BOOT_ANIMATION_STORE_VERSION 1u
#define BOOT_ANIMATION_STORE_START (EEPROM_ADDRESS_START - BOOT_ANIMATION_COUNT * BOOT_ANIMATION_STORE_SLOT_SIZE)
#define BOOT_ANIMATION_FLASH_TIMEOUT_MS 1000

static_assert(BOOT_ANIMATION_STORE_START % FLASH_SECTOR_SIZE == 0, "boot animation region must be sector aligned");
static_assert(BOOT_ANIMATION_STORE_SECTOR_SIZE == FLASH_SECTOR_SIZE, "slot header uses one flash sector");

extern char __flash_binary_end;

struct StoredBootAnimationHeader {
    uint32_t magic;
    uint16_t version;
    uint16_t frameCount;
    uint32_t dataLength;
    uint32_t totalMs;
    uint32_t crc32;
    char name[BOOT_ANIMATION_STORE_NAME_LEN];
};
static_assert(sizeof(StoredBootAnimationHeader) <= FLASH_PAGE_SIZE, "header must fit in one page");

static uintptr_t slotAddress(BootAnimationId id) {
    return BOOT_ANIMATION_STORE_START + (uintptr_t)id * BOOT_ANIMATION_STORE_SLOT_SIZE;
}

static const uint8_t* slotData(BootAnimationId id) {
    return reinterpret_cast<const uint8_t*>(slotAddress(id) + BOOT_ANIMATION_STORE_SECTOR_SIZE);
}

static bool validId(BootAnimationId id) {
    return (unsigned)id < BOOT_ANIMATION_COUNT;
}

bool bootAnimationStoreAvailable() {
    return reinterpret_cast<uintptr_t>(&__flash_binary_end) <= BOOT_ANIMATION_STORE_START;
}

uint32_t bootAnimationCrc32(const uint8_t* data, size_t length) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

static uint16_t readU16(const uint8_t* p) {
    return (uint16_t)(p[0] | (p[1] << 8));
}

// Walks the frame records. Fills `frames` when given (frameCount entries).
// Returns false unless exactly frameCount well-formed frames fill dataLength.
static bool parseFrames(const uint8_t* data, uint32_t dataLength, uint16_t frameCount,
                        BootAnimationFrame* frames, uint32_t* totalMs, bool decodeCheck) {
    uint8_t* scratch = nullptr;
    if (decodeCheck) {
        scratch = new (std::nothrow) uint8_t[BOOT_ANIMATION_FRAME_BYTES];
        if (scratch == nullptr) {
            return false;
        }
        memset(scratch, 0, BOOT_ANIMATION_FRAME_BYTES);
    }

    bool ok = true;
    uint32_t offset = 0;
    uint32_t total = 0;
    for (uint16_t i = 0; i < frameCount && ok; i++) {
        if (dataLength - offset < 4) {
            ok = false;
            break;
        }
        BootAnimationFrame frame;
        frame.delayMs = readU16(data + offset);
        frame.size = readU16(data + offset + 2);
        frame.data = data + offset + 4;
        offset += 4;
        if (frame.delayMs == 0 || frame.size == 0 || frame.size > dataLength - offset) {
            ok = false;
            break;
        }
        if (scratch != nullptr && !applyBootAnimationFrame(frame, scratch)) {
            ok = false;
            break;
        }
        if (frames != nullptr) {
            frames[i] = frame;
        }
        offset += frame.size;
        total += frame.delayMs;
    }
    delete[] scratch;

    if (!ok || offset != dataLength) {
        return false;
    }
    if (totalMs != nullptr) {
        *totalMs = total;
    }
    return true;
}

static const StoredBootAnimationHeader* readHeader(BootAnimationId id) {
    if (!validId(id) || !bootAnimationStoreAvailable()) {
        return nullptr;
    }
    const StoredBootAnimationHeader* header = reinterpret_cast<const StoredBootAnimationHeader*>(slotAddress(id));
    if (header->magic != BOOT_ANIMATION_STORE_MAGIC ||
        header->version != BOOT_ANIMATION_STORE_VERSION ||
        header->frameCount == 0 || header->frameCount > BOOT_ANIMATION_STORE_MAX_FRAMES ||
        header->dataLength == 0 || header->dataLength > BOOT_ANIMATION_STORE_MAX_BYTES) {
        return nullptr;
    }
    return header;
}

bool bootAnimationStoreInfo(BootAnimationId id, StoredBootAnimationInfo& info) {
    const StoredBootAnimationHeader* header = readHeader(id);
    if (header == nullptr) {
        return false;
    }
    info.frameCount = header->frameCount;
    info.totalMs = header->totalMs;
    info.dataLength = header->dataLength;
    memcpy(info.name, header->name, sizeof(info.name));
    info.name[sizeof(info.name) - 1] = '\0';
    return true;
}

void LoadedBootAnimation::reset() {
    delete[] ownedFrames;
    ownedFrames = nullptr;
    animation = { nullptr, 0, 0 };
    valid = false;
}

bool bootAnimationStoreLoad(BootAnimationId id, LoadedBootAnimation& out) {
    out.reset();
    const StoredBootAnimationHeader* header = readHeader(id);
    if (header == nullptr) {
        return false;
    }
    const uint8_t* data = slotData(id);
    if (bootAnimationCrc32(data, header->dataLength) != header->crc32) {
        return false;
    }
    BootAnimationFrame* frames = new (std::nothrow) BootAnimationFrame[header->frameCount];
    if (frames == nullptr) {
        return false;
    }
    uint32_t totalMs = 0;
    if (!parseFrames(data, header->dataLength, header->frameCount, frames, &totalMs, false)) {
        delete[] frames;
        return false;
    }
    out.ownedFrames = frames;
    out.animation = { frames, header->frameCount, totalMs };
    out.valid = true;
    return true;
}

bool loadBootAnimationForInputMode(InputMode mode, LoadedBootAnimation& out) {
    BootAnimationId id = bootAnimationIdForInputMode(mode);
    if (bootAnimationStoreLoad(id, out)) {
        return true;
    }
    const BootAnimation* builtin = getBuiltinBootAnimation(id);
    if (builtin == nullptr) {
        return false;
    }
    out.animation = *builtin;
    out.valid = true;
    return true;
}

// ---- Flash writes (core 0, web configurator) -------------------------------

struct FlashOperation {
    uint32_t offset;       // from the start of flash
    const uint8_t* data;   // nullptr = erase only
    size_t length;         // bytes to program (multiple of FLASH_PAGE_SIZE)
};

static void __no_inline_not_in_flash_func(eraseAndProgram)(void* param) {
    const FlashOperation* op = static_cast<const FlashOperation*>(param);
    flash_range_erase(op->offset, FLASH_SECTOR_SIZE);
    if (op->data != nullptr && op->length > 0) {
        flash_range_program(op->offset, op->data, op->length);
    }
}

const char* bootAnimationStoreResultName(BootAnimationStoreResult result) {
    switch (result) {
        case BOOT_ANIMATION_STORE_OK: return "ok";
        case BOOT_ANIMATION_STORE_ERR_PARAM: return "param";
        case BOOT_ANIMATION_STORE_ERR_UNAVAILABLE: return "unavailable";
        case BOOT_ANIMATION_STORE_ERR_MEMORY: return "memory";
        case BOOT_ANIMATION_STORE_ERR_FLASH: return "flash";
        case BOOT_ANIMATION_STORE_ERR_VERIFY: return "verify";
    }
    return "unknown";
}

// Erases one sector and optionally programs data into it, with core 1 paused.
static BootAnimationStoreResult writeSector(uintptr_t address, const uint8_t* data, size_t length) {
    if (address < BOOT_ANIMATION_STORE_START ||
        address + FLASH_SECTOR_SIZE > BOOT_ANIMATION_STORE_START + BOOT_ANIMATION_COUNT * BOOT_ANIMATION_STORE_SLOT_SIZE ||
        address % FLASH_SECTOR_SIZE != 0 || length > FLASH_SECTOR_SIZE || length % FLASH_PAGE_SIZE != 0) {
        return BOOT_ANIMATION_STORE_ERR_PARAM;
    }
    FlashOperation op = { (uint32_t)(address - XIP_BASE), data, length };
    if (flash_safe_execute(eraseAndProgram, &op, BOOT_ANIMATION_FLASH_TIMEOUT_MS) != PICO_OK) {
        return BOOT_ANIMATION_STORE_ERR_FLASH;
    }
    return BOOT_ANIMATION_STORE_OK;
}

static BootAnimationStoreResult checkSlot(BootAnimationId id) {
    if (!validId(id)) return BOOT_ANIMATION_STORE_ERR_PARAM;
    if (!bootAnimationStoreAvailable()) return BOOT_ANIMATION_STORE_ERR_UNAVAILABLE;
    return BOOT_ANIMATION_STORE_OK;
}

BootAnimationStoreResult bootAnimationStoreBegin(BootAnimationId id) {
    BootAnimationStoreResult result = checkSlot(id);
    if (result != BOOT_ANIMATION_STORE_OK) return result;
    return writeSector(slotAddress(id), nullptr, 0);
}

BootAnimationStoreResult bootAnimationStoreClear(BootAnimationId id) {
    return bootAnimationStoreBegin(id);
}

BootAnimationStoreResult bootAnimationStoreWriteChunk(BootAnimationId id, uint32_t offset, const uint8_t* data, size_t length) {
    BootAnimationStoreResult result = checkSlot(id);
    if (result != BOOT_ANIMATION_STORE_OK) return result;
    if (data == nullptr || length == 0 || offset % FLASH_SECTOR_SIZE != 0 || length > FLASH_SECTOR_SIZE ||
        offset + length > BOOT_ANIMATION_STORE_MAX_BYTES) {
        return BOOT_ANIMATION_STORE_ERR_PARAM;
    }
    // Pad to whole pages; the padding is never read (dataLength bounds it).
    size_t padded = (length + FLASH_PAGE_SIZE - 1) / FLASH_PAGE_SIZE * FLASH_PAGE_SIZE;
    uint8_t* buffer = new (std::nothrow) uint8_t[padded];
    if (buffer == nullptr) {
        return BOOT_ANIMATION_STORE_ERR_MEMORY;
    }
    memset(buffer, 0xFF, padded);
    memcpy(buffer, data, length);
    result = writeSector(slotAddress(id) + BOOT_ANIMATION_STORE_SECTOR_SIZE + offset, buffer, padded);
    delete[] buffer;
    return result;
}

BootAnimationStoreResult bootAnimationStoreCommit(BootAnimationId id, uint32_t dataLength, uint32_t crc32, const char* name) {
    BootAnimationStoreResult result = checkSlot(id);
    if (result != BOOT_ANIMATION_STORE_OK) return result;
    if (dataLength == 0 || dataLength > BOOT_ANIMATION_STORE_MAX_BYTES) {
        return BOOT_ANIMATION_STORE_ERR_PARAM;
    }
    const uint8_t* data = slotData(id);
    if (bootAnimationCrc32(data, dataLength) != crc32) {
        return BOOT_ANIMATION_STORE_ERR_VERIFY;
    }

    // Count frames and check that every one of them decodes.
    uint16_t frameCount = 0;
    uint32_t offset = 0;
    while (offset + 4 <= dataLength && frameCount < BOOT_ANIMATION_STORE_MAX_FRAMES) {
        offset += 4 + readU16(data + offset + 2);
        frameCount++;
    }
    uint32_t totalMs = 0;
    if (frameCount == 0 || offset != dataLength ||
        !parseFrames(data, dataLength, frameCount, nullptr, &totalMs, true)) {
        return BOOT_ANIMATION_STORE_ERR_VERIFY;
    }

    uint8_t page[FLASH_PAGE_SIZE];
    memset(page, 0xFF, sizeof(page));
    StoredBootAnimationHeader header;
    memset(&header, 0, sizeof(header));
    header.magic = BOOT_ANIMATION_STORE_MAGIC;
    header.version = BOOT_ANIMATION_STORE_VERSION;
    header.frameCount = frameCount;
    header.dataLength = dataLength;
    header.totalMs = totalMs;
    header.crc32 = crc32;
    if (name != nullptr) {
        strncpy(header.name, name, sizeof(header.name) - 1);
    }
    memcpy(page, &header, sizeof(header));
    return writeSector(slotAddress(id), page, sizeof(page));
}
