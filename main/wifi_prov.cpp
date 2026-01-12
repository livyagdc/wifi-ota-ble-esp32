#include "wifi_prov.hpp"

#include "esp_log.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_netif.h"

#include "wifi_provisioning/manager.h"
#include "wifi_provisioning/scheme_ble.h"

#include "ble_gatt.hpp"

static const char *TAG = "wifi_prov";

static bool s_wifi_connected = false;
static bool s_ble_started = false;

/* =====================================================
 * API pública
 * ===================================================== */
bool wifi_is_provisioned(void)
{
    bool provisioned = false;
    wifi_prov_mgr_is_provisioned(&provisioned);
    return provisioned;
}

bool wifi_is_connected(void)
{
    return s_wifi_connected;
}

/* =====================================================
 * Wi-Fi / IP events
 * ===================================================== */
static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_START) {

        ESP_LOGI(TAG, "Wi-Fi STA started, connecting...");
        esp_wifi_connect();
    }

    else if (event_base == WIFI_EVENT &&
             event_id == WIFI_EVENT_STA_DISCONNECTED) {

        s_wifi_connected = false;
        ESP_LOGW(TAG, "Wi-Fi disconnected, retrying...");
        esp_wifi_connect();
    }

    else if (event_base == IP_EVENT &&
             event_id == IP_EVENT_STA_GOT_IP) {

        s_wifi_connected = true;
        ESP_LOGI(TAG, "Wi-Fi conectado (IP obtido)");

        if (!s_ble_started) {
            ESP_LOGI(TAG, "Iniciando BLE NimBLE");
            s_ble_started = true;
            ble_init();
        }
    }
}

/* =====================================================
 * Provisioning events
 * ===================================================== */
static void prov_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    if (event_base == WIFI_PROV_EVENT &&
        event_id == WIFI_PROV_END) {

        ESP_LOGI(TAG, "Provisioning finalizado, reiniciando...");
        wifi_prov_mgr_deinit();
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_restart();
    }
}

/* =====================================================
 * Init
 * ===================================================== */
void wifi_prov_init(void)
{
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));

    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));

    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_PROV_EVENT, ESP_EVENT_ANY_ID, &prov_event_handler, NULL));

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    wifi_prov_mgr_config_t config = {
        .scheme = wifi_prov_scheme_ble,
        .scheme_event_handler = WIFI_PROV_SCHEME_BLE_EVENT_HANDLER_FREE_BTDM
    };

    ESP_ERROR_CHECK(wifi_prov_mgr_init(config));

    bool provisioned = false;
    wifi_prov_mgr_is_provisioned(&provisioned);

    if (!provisioned) {
        ESP_LOGI(TAG, "Iniciando provisioning BLE");

        wifi_prov_mgr_start_provisioning(
            WIFI_PROV_SECURITY_1,
            NULL,
            "ESP32-PROV",
            NULL
        );
    } else {
        ESP_LOGI(TAG, "Já provisionado, conectando Wi-Fi");

        wifi_prov_mgr_deinit();
        esp_wifi_set_mode(WIFI_MODE_STA);
        esp_wifi_start();
    }
}
