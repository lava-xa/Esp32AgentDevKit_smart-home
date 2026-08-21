#ifndef WAKE_WORD_H
#define WAKE_WORD_H

#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Start the always-on 16 kHz ESP-SR/WakeNet listener. */
esp_err_t wake_word_start(void);

/**
 * Stop wake-word capture and wait until I2S0 is free for a voice turn.
 * A failed/unavailable wake-word service does not block normal recording.
 */
esp_err_t wake_word_suspend(uint32_t timeout_ms);

/** Resume wake-word capture after recording and playback have released I2S0. */
void wake_word_resume(void);

#ifdef __cplusplus
}
#endif

#endif
