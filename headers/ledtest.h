#ifndef _LEDTEST_H_
#define _LEDTEST_H_

#include <stdint.h>
#include "NeoPico.h"
#include "hardware/sync.h"

// Colors shown on the LED chain in place of the animations, to find where each LED is.
// The web configurator (core 0) writes them and the LED add-on (core 1) shows them.
// Nothing is saved, and the test ends by itself when the page stops sending.

#define LED_TEST_BRIGHTNESS 0.15f // keeps a whole chain within what USB can power
#define LED_TEST_TIMEOUT_MIN_MS 1000u
#define LED_TEST_TIMEOUT_MAX_MS 60000u

struct LedTest {
    static inline uint32_t colors[FRAME_MAX] = {}; // 0xRRGGBB
    static inline volatile uint32_t activeCount = 0; // LEDs in the test, 0 = off
    static inline volatile uint32_t startMs = 0;
    static inline volatile uint32_t timeoutMs = 0;

    static void stop() { activeCount = 0; }

    // Call after filling in colors
    static void start(uint32_t count, uint32_t nowMs, uint32_t timeout) {
        startMs = nowMs;
        timeoutMs = timeout < LED_TEST_TIMEOUT_MIN_MS ? LED_TEST_TIMEOUT_MIN_MS : (timeout > LED_TEST_TIMEOUT_MAX_MS ? LED_TEST_TIMEOUT_MAX_MS : timeout);
        __dmb();
        activeCount = count < FRAME_MAX ? count : FRAME_MAX;
    }

    static uint32_t count(uint32_t nowMs) {
        const uint32_t active = activeCount;
        __dmb();
        // Core 0 may have just started a test, after this core read the time, so allow for a time before the start
        return (nowMs - startMs + 1000u) < (timeoutMs + 1000u) ? active : 0;
    }
};

#endif
