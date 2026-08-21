#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t wifi_config_init(void);
esp_err_t wifi_config_connect(const char *ssid, const char *password);
esp_err_t wifi_config_scan(void);
bool wifi_config_is_connected(void);
void wifi_config_screen_loaded(void);

#ifdef __cplusplus
}
#endif

#endif
