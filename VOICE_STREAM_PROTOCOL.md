# ESP32 local voice turn protocol (EVS2)

Endpoint: discovered over UDP/8765, then connected over TCP/8765. The ESP32
only stores the voice server address from the discovery reply. Home Assistant,
MCP and tool endpoints are resolved and used by the server; they are never
discovered or contacted directly by the ESP32.

Each push-to-talk utterance uses one TCP connection. Immediately after
connecting, the ESP32 sends an ASCII line containing its station MAC address:

```text
EVS2 device_id=<MAC> codec=G711A rate=8000 channels=1 frame_ms=20
```

After the newline, the ESP32 sends raw G.711 A-law microphone frames. Audio is
8 kHz mono and every 20 ms frame contains 160 bytes. When the user taps the
microphone button again (or the 30 second recording limit is reached), the
ESP32 half-closes the TCP write direction. The server reads EOF and then starts
Doubao ASR, DeepSeek/MCP, Home Assistant and Doubao TTS processing while
keeping its write direction open. Home Assistant credentials never leave the
server.

## Server response

Every response frame has an 8-byte header followed by its payload:

- bytes 0..3: four ASCII type bytes;
- bytes 4..7: unsigned payload length in network byte order;
- remaining bytes: payload.

Frame types:

- `USER`: recognized user text encoded as UTF-8;
- `TEXT`: final DeepSeek assistant text encoded as UTF-8;
- `AUDO`: 8 kHz mono G.711 A-law audio (may occur more than once);
- `ERRO`: UTF-8 error description;
- `DONE`: end of the response, with a zero-length payload.

After `DONE`, the server closes the connection. The ESP32 drains its playback
queue, returns to the ready state, and preserves the last user/assistant text on
the conversation screen.
