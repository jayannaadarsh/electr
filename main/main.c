#include "motor.h"
#include "safety.h"
#include "wifi_ctrl.h"

#include "esp_coexist.h"
#include "esp_log.h"
#include "nvs_flash.h"

/* WiFi web control (primary). BT off by default — it shares the ESP32 radio with WiFi. */
#ifndef ELECTR_WIFI_ENABLED
#define ELECTR_WIFI_ENABLED 1
#endif
#ifndef ELECTR_BT_ENABLED
#define ELECTR_BT_ENABLED 1
#endif

#if ELECTR_BT_ENABLED
#include "bt_spp.h"
#endif

static const char *TAG = "electr";

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(motor_init());
    ESP_ERROR_CHECK(safety_init());

    motor_start_task();
    safety_start_task();

#if ELECTR_BT_ENABLED
    ESP_ERROR_CHECK(bt_spp_start());
#endif

#if ELECTR_WIFI_ENABLED
    ESP_ERROR_CHECK(wifi_ctrl_start());
    ESP_LOGI(TAG, "Joining home WiFi — http://electr.local");
#endif

#if ELECTR_WIFI_ENABLED && ELECTR_BT_ENABLED
    esp_coex_preference_set(ESP_COEX_PREFER_BALANCE);
    bt_spp_refresh_discoverable();
#endif

#if ELECTR_BT_ENABLED
    ESP_LOGI(TAG, "Bluetooth: scan for \"adarsh_electro\"");
#endif

    ESP_LOGI(TAG, "ElectrCar ready — WiFi: http://electr.local");
}
