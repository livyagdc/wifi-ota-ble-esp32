#include "ota.hpp"

#include "esp_https_ota.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "OTA";

static void ota_task(void *arg)
{
    esp_http_client_config_t http_config = {
        .url = "http://192.168.212.10:8000/led-ota-ble-2.bin",
        .timeout_ms = 5000,
    };

    esp_https_ota_config_t ota_config = {
        .http_config = &http_config,
    };

    ESP_LOGI(TAG, "Iniciando OTA...");

    esp_err_t ret = esp_https_ota(&ota_config);

    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "OTA OK, reiniciando");
        esp_restart();
    } else {
        ESP_LOGE(TAG, "OTA falhou (%s)", esp_err_to_name(ret));
    }

    vTaskDelete(NULL);
}

void ota_start(void)
{
    xTaskCreate(
        ota_task,
        "ota_task",
        8192,
        NULL,
        5,
        NULL
    );
}