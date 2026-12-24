#ifndef _LEDNOISE_H_
#define _LEDNOISE_H_

#include <stdint.h>

// Sending data to the LED strip disturbs the ADC: every stick axis spikes during the
// transfer, and an axis with a weak contact then needs several ms to settle again.
// The LED add-on (core 1) records each transfer here, and the analog add-on (core 0)
// keeps the previous stick reading until the axis has settled.

#define LED_NOISE_SPIKE_US 1000u     // after the transfer no reading can be trusted
#define LED_NOISE_MOVE_THRESHOLD 400 // ADC steps: larger than the sag while settling, so it is a real move
#define LED_NOISE_MAX_SETTLE_MS 20u
#define LED_NOISE_MAX_HOLD_US 22000u // LEDs update every 25 ms at most, so readings always get through in between
#define LED_NOISE_CALIBRATION_SETTLE_US 12000u

struct LedNoise {
    static inline volatile uint32_t startUs = 0;
    static inline volatile uint32_t transferUs = 0; // 0 = nothing sent yet

    // Call right before the transfer. 24 or 32 bits per LED at 800 kHz.
    static void begin(uint32_t nowUs, uint32_t ledCount, bool rgbw) {
        startUs = nowUs;
        transferUs = ledCount * (rgbw ? 40u : 30u);
    }

    static bool isSettled(uint32_t nowUs, uint32_t settleUs) {
        const uint32_t transfer = transferUs;
        return transfer == 0 || (nowUs - startUs) >= transfer + settleUs;
    }

    // The value to use for one axis. `held` is the value used last time.
    static uint16_t filter(uint16_t raw, uint16_t held, uint32_t nowUs, uint32_t settleUs) {
        if (settleUs == 0 || isSettled(nowUs, settleUs) || nowUs - startUs >= LED_NOISE_MAX_HOLD_US) return raw;
        if (!isSettled(nowUs, LED_NOISE_SPIKE_US)) return held;
        const int32_t delta = (int32_t)raw - (int32_t)held;
        return (delta > LED_NOISE_MOVE_THRESHOLD || delta < -LED_NOISE_MOVE_THRESHOLD) ? raw : held;
    }
};

#endif
