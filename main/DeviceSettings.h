#ifndef DEVICE_SETTINGS_H
#define DEVICE_SETTINGS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DEVICE_SETTINGS_VOICE_SERVER_IP_BYTES 16
#define DEVICE_SETTINGS_DEFAULT_VOICE_SERVER_PORT 8765

void device_settings_init(void);
void device_settings_set_volume(int value);
void device_settings_set_brightness(int value);
/** Temporarily use minimum brightness without changing the user's setting. */
void device_settings_set_display_dimmed(bool dimmed);
int device_settings_get_volume(void);
int device_settings_get_brightness(void);

/** Persist the LAN voice server verified by automatic service discovery. */
esp_err_t device_settings_set_discovered_voice_server(
    const char *voice_server_ip);

/** Copy the current voice endpoint into caller-owned storage. */
void device_settings_get_voice_server(char *ip_address, size_t ip_address_size,
                                      uint16_t *port);

#ifdef __cplusplus
}
#endif

#endif
