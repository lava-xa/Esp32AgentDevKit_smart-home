#ifndef VOICE_STREAM_H
#define VOICE_STREAM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    VOICE_STREAM_STATE_IDLE = 0,
    VOICE_STREAM_STATE_WAITING_FOR_WIFI,
    VOICE_STREAM_STATE_CONNECTING,
    VOICE_STREAM_STATE_RECORDING,
    VOICE_STREAM_STATE_FINISHING_RECORDING,
    VOICE_STREAM_STATE_WAITING_RESPONSE,
    VOICE_STREAM_STATE_PLAYING,
    VOICE_STREAM_STATE_SERVER_UNAVAILABLE,
    VOICE_STREAM_STATE_STOPPING,
    VOICE_STREAM_STATE_AUDIO_ERROR,
    VOICE_STREAM_STATE_PROTOCOL_ERROR,
} voice_stream_state_t;

/** Start one push-to-talk utterance. Audio is G.711 A-law, 8 kHz mono. */
esp_err_t voice_stream_start_recording(void);

/** Finish microphone input and wait for the server response on the same socket. */
void voice_stream_finish_recording(void);

/** Cancel recording, response reception, or playback. */
void voice_stream_cancel(void);

bool voice_stream_is_active(void);
bool voice_stream_is_recording(void);
voice_stream_state_t voice_stream_get_state(void);

/** Text revision changes whenever USER, TEXT, or ERRO is received. */
uint32_t voice_stream_get_text_revision(void);
void voice_stream_copy_user_text(char *destination, size_t size);
void voice_stream_copy_assistant_text(char *destination, size_t size);

#ifdef __cplusplus
}
#endif

#endif
