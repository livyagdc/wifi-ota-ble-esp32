#include "ble_gatt.hpp"
#include <string.h>

extern "C" {
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_gap.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
}

#include "led.hpp"
#include "ota.hpp"
#include "esp_log.h"

static const char *TAG = "BLE";
static uint8_t ble_addr_type;

/* =====================================================
 * UUIDs
 * ===================================================== */
static const ble_uuid16_t svc_uuid     = BLE_UUID16_INIT(0x1234);
static const ble_uuid16_t led_chr_uuid = BLE_UUID16_INIT(0x1235);
static const ble_uuid16_t ota_chr_uuid = BLE_UUID16_INIT(0x1236);

/* =====================================================
 * GAP events
 * ===================================================== */
static int ble_gap_event_cb(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {

    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            ESP_LOGI(TAG, "Cliente conectado");
        } else {
            ESP_LOGI(TAG, "Falha de conexão");
        }
        break;

    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "Cliente desconectado, retomando advertising");
        ble_gap_adv_start(
            ble_addr_type,
            NULL,
            BLE_HS_FOREVER,
            NULL,
            ble_gap_event_cb,
            NULL
        );
        break;

    default:
        break;
    }
    return 0;
}

/* =====================================================
 * Advertising
 * ===================================================== */
static void ble_advertise(void)
{
    struct ble_gap_adv_params adv_params;
    struct ble_hs_adv_fields fields;

    memset(&adv_params, 0, sizeof(adv_params));
    memset(&fields, 0, sizeof(fields));

    const char *name = ble_svc_gap_device_name();

    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.name = (uint8_t *)name;
    fields.name_len = strlen(name);
    fields.name_is_complete = 1;

    ble_gap_adv_set_fields(&fields);

    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;

    ble_gap_adv_start(
        ble_addr_type,
        NULL,
        BLE_HS_FOREVER,
        &adv_params,
        ble_gap_event_cb,
        NULL
    );

    ESP_LOGI(TAG, "Advertising iniciado");
}

/* =====================================================
 * Sync callback
 * ===================================================== */
static void ble_on_sync(void)
{
    ble_hs_id_infer_auto(0, &ble_addr_type);
    ble_advertise();
}

/* =====================================================
 * GATT write callback
 * ===================================================== */
static int gatt_write_cb(uint16_t,
                         uint16_t,
                         struct ble_gatt_access_ctxt *ctxt,
                         void *arg)
{
    if (ctxt->om->om_len < 1) {
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    }

    uint8_t cmd = ctxt->om->om_data[0];

    if (arg == (void *)1) {
        led_set(cmd ? 1 : 0);
        ESP_LOGI(TAG, "LED -> %d", cmd);
    }
    else if (arg == (void *)2) {
        ESP_LOGI(TAG, "OTA disparado via BLE");
        ota_start();
    }

    return 0;
}

/* =====================================================
 * GATT characteristics
 * ===================================================== */
static const struct ble_gatt_chr_def gatt_chars[] = {
    {
        (ble_uuid_t *)&led_chr_uuid,
        gatt_write_cb,
        (void *)1,
        NULL,
        BLE_GATT_CHR_F_WRITE,
        0,
        0,
        NULL
    },
    {
        (ble_uuid_t *)&ota_chr_uuid,
        gatt_write_cb,
        (void *)2,
        NULL,
        BLE_GATT_CHR_F_WRITE,
        0,
        0,
        NULL
    },
    {0}
};

/* =====================================================
 * GATT services
 * ===================================================== */
static const struct ble_gatt_svc_def gatt_svcs[] = {
    {
        BLE_GATT_SVC_TYPE_PRIMARY,
        (ble_uuid_t *)&svc_uuid,
        NULL,
        gatt_chars
    },
    {0}
};

/* =====================================================
 * Host task
 * ===================================================== */
static void ble_host_task(void *)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

/* =====================================================
 * Init
 * ===================================================== */
void ble_init(void)
{
    ESP_LOGI(TAG, "Inicializando NimBLE");

    nimble_port_init();
    ble_svc_gap_init();
    ble_svc_gatt_init();

    ble_gatts_count_cfg(gatt_svcs);
    ble_gatts_add_svcs(gatt_svcs);

    ble_svc_gap_device_name_set("ESP32-OTA-BLE");
    ble_hs_cfg.sync_cb = ble_on_sync;

    nimble_port_freertos_init(ble_host_task);
}
