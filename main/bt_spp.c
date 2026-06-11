#include "bt_spp.h"

#include "cmd.h"
#include "esp_bt.h"
#include "esp_bt_device.h"
#include "esp_bt_main.h"
#include "esp_gap_bt_api.h"
#include "esp_log.h"
#include "esp_spp_api.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdio.h>
#include <string.h>

#define TAG "bt_spp"
#define BT_DEVICE_NAME "adarsh_electro"
#define SPP_RX_BUF_SIZE 64

static uint8_t s_rx_buf[SPP_RX_BUF_SIZE];
static size_t s_rx_len = 0;
static uint32_t s_spp_handle = 0;
static bool s_bt_ready = false;

static void bt_make_discoverable(void)
{
    if (!s_bt_ready) {
        return;
    }
    esp_err_t err = esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE, ESP_BT_GENERAL_DISCOVERABLE);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "set_scan_mode failed: %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "Discoverable as \"%s\"", BT_DEVICE_NAME);
    }
}

static void bt_discoverable_task(void *arg)
{
    (void)arg;
    while (true) {
        bt_make_discoverable();
        vTaskDelay(pdMS_TO_TICKS(15000));
    }
}

static void spp_send(const char *msg)
{
    if (!s_spp_handle || !msg) {
        return;
    }
    size_t len = strlen(msg);
    esp_spp_write(s_spp_handle, (int)len, (uint8_t *)msg);
}

static void spp_flush_line(void)
{
    if (s_rx_len == 0) {
        return;
    }

    s_rx_buf[s_rx_len] = '\0';
    ESP_LOGI(TAG, "RX: %s", (char *)s_rx_buf);
    cmd_handle_bt_line((const char *)s_rx_buf, s_rx_len);

    char ack[80];
    snprintf(ack, sizeof(ack), "OK: %s\r\n", (char *)s_rx_buf);
    spp_send(ack);

    s_rx_len = 0;
}

static void spp_rx_append(const uint8_t *data, size_t len)
{
    bool got_terminator = false;

    for (size_t i = 0; i < len; i++) {
        char c = (char)data[i];

        if (c == '\n' || c == '\r') {
            got_terminator = true;
            spp_flush_line();
            continue;
        }

        if (s_rx_len < SPP_RX_BUF_SIZE - 1) {
            s_rx_buf[s_rx_len++] = (uint8_t)c;
        }
    }

    if (!got_terminator && s_rx_len > 0 && s_rx_len <= 4) {
        spp_flush_line();
    }
}

static void bt_gap_cb(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t *param)
{
    switch (event) {
    case ESP_BT_GAP_AUTH_CMPL_EVT:
        if (param->auth_cmpl.stat == ESP_BT_STATUS_SUCCESS) {
            ESP_LOGI(TAG, "BT paired");
        } else {
            ESP_LOGW(TAG, "BT pair failed");
        }
        break;
    case ESP_BT_GAP_MODE_CHG_EVT:
        ESP_LOGI(TAG, "BT mode now %d", param->mode_chg.mode);
        bt_make_discoverable();
        break;
    default:
        break;
    }
}

static void bt_spp_cb(esp_spp_cb_event_t event, esp_spp_cb_param_t *param)
{
    switch (event) {
    case ESP_SPP_INIT_EVT:
        ESP_LOGI(TAG, "SPP init OK");
        esp_bt_gap_set_device_name(BT_DEVICE_NAME);
        bt_make_discoverable();
        esp_spp_start_srv(ESP_SPP_SEC_NONE, ESP_SPP_ROLE_SLAVE, 0, "SPP_SERVER");
        break;
    case ESP_SPP_SRV_OPEN_EVT:
        s_spp_handle = param->srv_open.handle;
        s_rx_len = 0;
        ESP_LOGI(TAG, "Phone connected");
        spp_send("ElectrCar ready\r\n");
        break;
    case ESP_SPP_CLOSE_EVT:
        ESP_LOGI(TAG, "Phone disconnected");
        s_spp_handle = 0;
        s_rx_len = 0;
        cmd_handle_bt_line("S", 1);
        bt_make_discoverable();
        break;
    case ESP_SPP_DATA_IND_EVT:
        if (param->data_ind.len > 0) {
            spp_rx_append(param->data_ind.data, param->data_ind.len);
        }
        break;
    default:
        break;
    }
}

esp_err_t bt_spp_start(void)
{
    esp_bt_controller_mem_release(ESP_BT_MODE_BLE);

    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bt_cfg));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_CLASSIC_BT));

    esp_bluedroid_config_t bluedroid_cfg = BT_BLUEDROID_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bluedroid_init_with_cfg(&bluedroid_cfg));
    ESP_ERROR_CHECK(esp_bluedroid_enable());

    ESP_ERROR_CHECK(esp_bt_gap_register_callback(bt_gap_cb));
    ESP_ERROR_CHECK(esp_spp_register_callback(bt_spp_cb));

    esp_spp_cfg_t spp_cfg = {
        .mode = ESP_SPP_MODE_CB,
        .enable_l2cap_ertm = false,
        .tx_buffer_size = 0,
    };
    ESP_ERROR_CHECK(esp_spp_enhanced_init(&spp_cfg));

    s_bt_ready = true;
    bt_make_discoverable();
    xTaskCreate(bt_discoverable_task, "bt_adv", 2048, NULL, 3, NULL);

    ESP_LOGI(TAG, "Bluetooth started — scan for \"%s\"", BT_DEVICE_NAME);
    return ESP_OK;
}

void bt_spp_refresh_discoverable(void)
{
    bt_make_discoverable();
}
