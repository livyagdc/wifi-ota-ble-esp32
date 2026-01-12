#include <stdio.h>
#include "esp_log.h"
#include "esp_ota_ops.h"

extern "C" {
#include "nvs_flash.h"
}

#include "led.hpp"
#include "wifi_prov.hpp"

extern "C" void app_main(void)
{
    esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
    if (err == ESP_OK) {
        ESP_LOGI("OTA", "Firmware marcado como válido");
    }

    ESP_ERROR_CHECK(nvs_flash_init());
    led_init();

    ESP_LOGI("MAIN", "Inicializando Wi-Fi provisioning");
    ESP_LOGI("MAIN", "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA");
    wifi_prov_init();
}
