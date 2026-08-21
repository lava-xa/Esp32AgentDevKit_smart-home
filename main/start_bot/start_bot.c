/*
 * ESPRESSIF MIT License
 *
 * Copyright (c) 2018 <ESPRESSIF SYSTEMS (SHANGHAI) PTE LTD>
 *
 * Permission is hereby granted for use on all ESPRESSIF SYSTEMS products, in which case,
 * it is free of charge, to any person obtaining a copy of this software and associated
 * documentation files (the "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the Software is furnished
 * to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all copies or
 * substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_http_client.h"
#include "start_bot.h"
#include "cJSON.h"
#include "config.h"
#if START_BOT
static const char *TAG = "start_bot";
static char response_data[1048];
static size_t response_len;
static bool response_overflow;
// http客户端的事件处理回调函数
static esp_err_t http_client_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id)
    {
    case HTTP_EVENT_ON_CONNECTED:
        response_len = 0;
        response_overflow = false;
        response_data[0] = '\0';
        break;
    case HTTP_EVENT_ON_DATA:
        if (evt->user_data)
        {
            size_t available = sizeof(response_data) - response_len - 1;
            size_t copy_len = evt->data_len < available ? evt->data_len : available;
            memcpy((char *)evt->user_data + response_len, evt->data, copy_len);
            response_len += copy_len;
            response_data[response_len] = '\0';
            if (copy_len != evt->data_len)
            {
                response_overflow = true;
            }
        }
        break;
    case HTTP_EVENT_ON_FINISH:
    case HTTP_EVENT_DISCONNECTED:
    case HTTP_EVENT_ERROR:
        break;
    default:
        break;
    }

    return ESP_OK;
}

bool startRTCBot(void)
{
    bool success = false;
    esp_http_client_handle_t client = NULL;
    char *request_params = NULL;

    cJSON *root = cJSON_CreateObject();
    if (!root)
    {
        ESP_LOGE(TAG, "Failed to create request object");
        return false;
    }

    cJSON_AddStringToObject(root, "deviceId", DEVICE_ID);
    cJSON_AddStringToObject(root, "productId", PRODUCT_ID);
    request_params = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (!request_params)
    {
        ESP_LOGE(TAG, "Failed to create request parameters");
        return false;
    }
    ESP_LOGW(TAG, "Chat request: %s", request_params);

    esp_http_client_config_t http_config = {
        .url = TEST_SERVER_URL,
        .event_handler = http_client_event_handler,
        .user_data = response_data,
    };
    client = esp_http_client_init(&http_config);
    if (!client)
    {
        ESP_LOGE(TAG, "Failed to initialize HTTP client");
        goto cleanup;
    }

    esp_http_client_set_method(client, HTTP_METHOD_POST);
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, request_params, strlen(request_params));

    esp_err_t err = esp_http_client_perform(client);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Chat HTTP POST failed: %s", esp_err_to_name(err));
        goto cleanup;
    }

    int status_code = esp_http_client_get_status_code(client);
    ESP_LOGI(TAG, "HTTP POST status = %d, content_length = %" PRId64,
             status_code, esp_http_client_get_content_length(client));
    if (status_code < 200 || status_code >= 300)
    {
        ESP_LOGW(TAG, "RTC credential service rejected the request (HTTP %d)", status_code);
        goto cleanup;
    }
    if (response_overflow || response_len == 0)
    {
        if (response_overflow)
        {
            ESP_LOGE(TAG, "RTC credential response is too large");
        }
        else
        {
            ESP_LOGE(TAG, "RTC credential response is empty");
        }
        goto cleanup;
    }

    cJSON *json = cJSON_Parse(response_data);
    if (!json)
    {
        ESP_LOGE(TAG, "RTC credential response is not valid JSON");
        goto cleanup;
    }

    cJSON *data = cJSON_GetObjectItemCaseSensitive(json, "data");
    cJSON *inner_data = cJSON_GetObjectItemCaseSensitive(data, "data");
    cJSON *room_id = cJSON_GetObjectItemCaseSensitive(inner_data, "room_id");
    cJSON *uid = cJSON_GetObjectItemCaseSensitive(inner_data, "uid");
    cJSON *app_id = cJSON_GetObjectItemCaseSensitive(inner_data, "app_id");
    cJSON *token = cJSON_GetObjectItemCaseSensitive(inner_data, "token");
    if (!cJSON_IsString(room_id) || !room_id->valuestring || !room_id->valuestring[0] ||
        !cJSON_IsString(uid) || !uid->valuestring || !uid->valuestring[0] ||
        !cJSON_IsString(app_id) || !app_id->valuestring || !app_id->valuestring[0] ||
        !cJSON_IsString(token) || !token->valuestring || !token->valuestring[0])
    {
        ESP_LOGE(TAG, "RTC credential response is missing required fields");
        cJSON_Delete(json);
        goto cleanup;
    }

    char *new_room_id = strdup(room_id->valuestring);
    char *new_uid = strdup(uid->valuestring);
    char *new_app_id = strdup(app_id->valuestring);
    char *new_token = strdup(token->valuestring);
    cJSON_Delete(json);
    if (!new_room_id || !new_uid || !new_app_id || !new_token)
    {
        free(new_room_id);
        free(new_uid);
        free(new_app_id);
        free(new_token);
        ESP_LOGE(TAG, "Not enough memory for RTC credentials");
        goto cleanup;
    }

    free(global_roomid);
    free(global_uid);
    free(global_appid);
    free(global_token);
    global_roomid = new_room_id;
    global_uid = new_uid;
    global_appid = new_app_id;
    global_token = new_token;
    success = true;
    ESP_LOGI(TAG, "RTC credentials received for room %s", global_roomid);

cleanup:
    free(request_params);
    if (client)
    {
        esp_http_client_cleanup(client);
    }
    return success;
}
#endif
