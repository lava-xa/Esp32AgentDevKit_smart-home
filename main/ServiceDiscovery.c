#include "ServiceDiscovery.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "esp_log.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"

#define DISCOVERY_PORT DEVICE_SETTINGS_DEFAULT_VOICE_SERVER_PORT
#define DISCOVERY_REQUEST "ESP32_SMART_HOME_DISCOVER_V1\n"
#define DISCOVERY_RESPONSE "ESP32_SMART_HOME_V1"
#define DISCOVERY_TASK_STACK_SIZE 6144
#define DISCOVERY_TASK_PRIORITY 4
#define DISCOVERY_TIMEOUT_MS 12000

static const char *TAG = "SERVICE_DISCOVERY";
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_task_active;
static service_discovery_snapshot_t s_snapshot = {
    .state = SERVICE_DISCOVERY_IDLE,
};

static void set_state(service_discovery_state_t state)
{
    portENTER_CRITICAL(&s_lock);
    s_snapshot.state = state;
    s_snapshot.revision++;
    portEXIT_CRITICAL(&s_lock);
}

static bool get_station_ip_info(esp_netif_ip_info_t *ip_info)
{
    esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    return netif != NULL && ip_info != NULL &&
           esp_netif_get_ip_info(netif, ip_info) == ESP_OK &&
           ip_info->ip.addr != 0;
}

static bool parse_response(const char *response, const struct sockaddr_in *source,
                           char *voice_ip, size_t voice_ip_size)
{
    unsigned int voice_port = 0;
    int consumed = 0;
    int fields = sscanf(response, DISCOVERY_RESPONSE " voice_port=%u%n",
                        &voice_port, &consumed);
    if (fields != 1 || voice_port != DISCOVERY_PORT || consumed <= 0 ||
        (response[consumed] != '\0' && response[consumed] != '\r' &&
         response[consumed] != '\n' && response[consumed] != ' ')) {
        return false;
    }

    return inet_ntop(AF_INET, &source->sin_addr, voice_ip, voice_ip_size) !=
           NULL;
}

static void discovery_task(void *argument)
{
    (void)argument;
    int socket_fd = -1;
    char found_voice_ip[DEVICE_SETTINGS_VOICE_SERVER_IP_BYTES] = {0};
    esp_netif_ip_info_t ip_info = {0};

    if (!get_station_ip_info(&ip_info)) {
        set_state(SERVICE_DISCOVERY_NO_WIFI);
        goto finished;
    }

    socket_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_fd < 0) {
        ESP_LOGE(TAG, "Unable to create discovery socket: errno %d", errno);
        set_state(SERVICE_DISCOVERY_NOT_FOUND);
        goto finished;
    }

    const int enabled = 1;
    setsockopt(socket_fd, SOL_SOCKET, SO_BROADCAST, &enabled, sizeof(enabled));
    struct timeval receive_timeout = {
        .tv_sec = 1,
        .tv_usec = 0,
    };
    setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO, &receive_timeout,
               sizeof(receive_timeout));

    struct sockaddr_in destination = {
        .sin_family = AF_INET,
        .sin_port = htons(DISCOVERY_PORT),
    };
    destination.sin_addr.s_addr =
        (ip_info.ip.addr & ip_info.netmask.addr) | ~ip_info.netmask.addr;

    ESP_LOGI(TAG, "Scanning LAN for voice server UDP/%u", DISCOVERY_PORT);
    TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(DISCOVERY_TIMEOUT_MS);
    TickType_t next_broadcast = 0;
    while ((int32_t)(xTaskGetTickCount() - deadline) < 0) {
        TickType_t now = xTaskGetTickCount();
        if ((int32_t)(now - next_broadcast) >= 0) {
            sendto(socket_fd, DISCOVERY_REQUEST, strlen(DISCOVERY_REQUEST), 0,
                   (struct sockaddr *)&destination, sizeof(destination));
            next_broadcast = now + pdMS_TO_TICKS(2000);
        }

        char response[160];
        struct sockaddr_in source = {0};
        socklen_t source_length = sizeof(source);
        int received = recvfrom(socket_fd, response, sizeof(response) - 1, 0,
                                (struct sockaddr *)&source, &source_length);
        if (received <= 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
                continue;
            }
            break;
        }
        response[received] = '\0';
        if (parse_response(response, &source, found_voice_ip,
                           sizeof(found_voice_ip))) {
            break;
        }
    }

    if (found_voice_ip[0] != '\0') {
        esp_err_t result =
            device_settings_set_discovered_voice_server(found_voice_ip);
        if (result == ESP_OK) {
            portENTER_CRITICAL(&s_lock);
            strlcpy(s_snapshot.voice_server_ip, found_voice_ip,
                    sizeof(s_snapshot.voice_server_ip));
            s_snapshot.state = SERVICE_DISCOVERY_READY;
            s_snapshot.revision++;
            portEXIT_CRITICAL(&s_lock);
            ESP_LOGI(TAG, "Found voice server %s:%u", found_voice_ip,
                     DISCOVERY_PORT);
        } else {
            ESP_LOGE(TAG, "Unable to save discovered voice server: %s",
                     esp_err_to_name(result));
            set_state(SERVICE_DISCOVERY_NOT_FOUND);
        }
    } else {
        ESP_LOGW(TAG, "No compatible smart-home voice server replied");
        set_state(SERVICE_DISCOVERY_NOT_FOUND);
    }

finished:
    if (socket_fd >= 0) {
        close(socket_fd);
    }
    portENTER_CRITICAL(&s_lock);
    s_task_active = false;
    portEXIT_CRITICAL(&s_lock);
    vTaskDelete(NULL);
}

esp_err_t service_discovery_start(void)
{
    portENTER_CRITICAL(&s_lock);
    if (s_task_active) {
        portEXIT_CRITICAL(&s_lock);
        return ESP_ERR_INVALID_STATE;
    }
    s_task_active = true;
    s_snapshot.state = SERVICE_DISCOVERY_SCANNING;
    s_snapshot.revision++;
    portEXIT_CRITICAL(&s_lock);

    if (xTaskCreate(discovery_task, "service_discovery",
                    DISCOVERY_TASK_STACK_SIZE, NULL,
                    DISCOVERY_TASK_PRIORITY, NULL) != pdPASS) {
        portENTER_CRITICAL(&s_lock);
        s_task_active = false;
        s_snapshot.state = SERVICE_DISCOVERY_NOT_FOUND;
        s_snapshot.revision++;
        portEXIT_CRITICAL(&s_lock);
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

bool service_discovery_wait_for_voice_server(uint32_t timeout_ms)
{
    TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(timeout_ms);
    while ((int32_t)(xTaskGetTickCount() - deadline) < 0) {
        bool active;
        portENTER_CRITICAL(&s_lock);
        active = s_task_active;
        portEXIT_CRITICAL(&s_lock);
        if (!active) {
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    char voice_ip[DEVICE_SETTINGS_VOICE_SERVER_IP_BYTES];
    device_settings_get_voice_server(voice_ip, sizeof(voice_ip), NULL);
    return voice_ip[0] != '\0';
}

void service_discovery_get_snapshot(service_discovery_snapshot_t *snapshot)
{
    if (snapshot == NULL) {
        return;
    }
    portENTER_CRITICAL(&s_lock);
    *snapshot = s_snapshot;
    portEXIT_CRITICAL(&s_lock);

    if (snapshot->voice_server_ip[0] == '\0') {
        device_settings_get_voice_server(snapshot->voice_server_ip,
                                         sizeof(snapshot->voice_server_ip),
                                         NULL);
    }
}
