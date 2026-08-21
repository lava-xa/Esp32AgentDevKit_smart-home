#ifndef SERVICE_DISCOVERY_H
#define SERVICE_DISCOVERY_H

#include <stdbool.h>
#include <stdint.h>

#include "DeviceSettings.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SERVICE_DISCOVERY_IDLE = 0,
    SERVICE_DISCOVERY_SCANNING,
    SERVICE_DISCOVERY_READY,
    SERVICE_DISCOVERY_NOT_FOUND,
    SERVICE_DISCOVERY_NO_WIFI,
} service_discovery_state_t;

typedef struct {
    service_discovery_state_t state;
    char voice_server_ip[DEVICE_SETTINGS_VOICE_SERVER_IP_BYTES];
    uint32_t revision;
} service_discovery_snapshot_t;

/** Start a non-blocking LAN scan. A scan already in progress is left running. */
esp_err_t service_discovery_start(void);

/** Wait for the current scan and report whether a voice server is available. */
bool service_discovery_wait_for_voice_server(uint32_t timeout_ms);

void service_discovery_get_snapshot(service_discovery_snapshot_t *snapshot);

#ifdef __cplusplus
}
#endif

#endif
