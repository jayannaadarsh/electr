#include "wifi_ctrl.h"
#include "wifi_secrets.h"

#include "bt_spp.h"
#include "cmd.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "mdns.h"
#include "motor.h"
#include "safety.h"

#include <stdio.h>
#include <string.h>

#define TAG "wifi"

#define WIFI_TX_POWER       78
#define MDNS_HOSTNAME       "electr"

extern const uint8_t web_ui_html_start[] asm("_binary_web_ui_html_start");
extern const uint8_t web_ui_html_end[] asm("_binary_web_ui_html_end");

static httpd_handle_t s_server = NULL;
static bool s_got_ip = false;

static void wifi_stop_motors(void)
{
    cmd_handle_json("{\"drive\":0,\"steer\":0}", 21);
}

static esp_err_t root_get_handler(httpd_req_t *req)
{
    const size_t len = (size_t)(web_ui_html_end - web_ui_html_start);
    httpd_resp_set_type(req, "text/html");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_send(req, (const char *)web_ui_html_start, len);
    return ESP_OK;
}

static esp_err_t api_drive_post_handler(httpd_req_t *req)
{
    char buf[128] = {0};
    int received = 0;
    int total = req->content_len;

    if (total <= 0 || total >= (int)sizeof(buf)) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Bad body");
        return ESP_FAIL;
    }

    while (received < total) {
        int r = httpd_req_recv(req, buf + received, total - received);
        if (r <= 0) {
            if (r == HTTPD_SOCK_ERR_TIMEOUT) {
                continue;
            }
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Recv failed");
            return ESP_FAIL;
        }
        received += r;
    }

    cmd_handle_json(buf, (size_t)received);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_sendstr(req, "{\"ok\":true}");
    return ESP_OK;
}

static esp_err_t api_status_get_handler(httpd_req_t *req)
{
    int8_t target = 0, current = 0;
    motor_get_debug(&target, &current);
    char resp[160];
    snprintf(resp, sizeof(resp),
             "{\"max_duty\":%u,\"max_steer\":%u,\"estop\":%s,"
             "\"drive_target\":%d,\"drive_current\":%d}",
             motor_get_max_duty_pct(),
             motor_get_max_steer_pct(),
             safety_is_estop_pressed() ? "true" : "false",
             target, current);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_sendstr(req, resp);
    return ESP_OK;
}

static const httpd_uri_t root_uri = {
    .uri = "/",
    .method = HTTP_GET,
    .handler = root_get_handler,
};

static const httpd_uri_t api_drive_uri = {
    .uri = "/api/drive",
    .method = HTTP_POST,
    .handler = api_drive_post_handler,
};

static const httpd_uri_t api_status_uri = {
    .uri = "/api/status",
    .method = HTTP_GET,
    .handler = api_status_get_handler,
};

static esp_err_t start_http_server(void)
{
    if (s_server) {
        return ESP_OK;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_open_sockets = 4;
    config.lru_purge_enable = true;
    config.keep_alive_enable = true;
    config.keep_alive_idle = 30;
    config.keep_alive_interval = 5;
    config.keep_alive_count = 3;
    config.recv_wait_timeout = 5;
    config.send_wait_timeout = 5;
    config.stack_size = 8192;

    if (httpd_start(&s_server, &config) != ESP_OK) {
        return ESP_FAIL;
    }

    httpd_register_uri_handler(s_server, &root_uri);
    httpd_register_uri_handler(s_server, &api_drive_uri);
    httpd_register_uri_handler(s_server, &api_status_uri);
    ESP_LOGI(TAG, "HTTP server on port %d", config.server_port);
    return ESP_OK;
}

static void start_mdns(void)
{
    ESP_ERROR_CHECK(mdns_init());
    ESP_ERROR_CHECK(mdns_hostname_set(MDNS_HOSTNAME));
    ESP_ERROR_CHECK(mdns_instance_name_set("ElectrCar"));
    ESP_ERROR_CHECK(mdns_service_add(NULL, "_http", "_tcp", 80, NULL, 0));
    ESP_LOGI(TAG, "mDNS: http://%s.local", MDNS_HOSTNAME);
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        s_got_ip = false;
        ESP_LOGW(TAG, "Lost home WiFi — reconnecting, motors stopped");
        wifi_stop_motors();
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *event = (const ip_event_got_ip_t *)event_data;
        s_got_ip = true;
        ESP_LOGI(TAG, "Joined home WiFi — open http://" IPSTR " or http://%s.local",
                 IP2STR(&event->ip_info.ip), MDNS_HOSTNAME);
        ESP_ERROR_CHECK(start_http_server());
        start_mdns();
        bt_spp_refresh_discoverable();
    }
}

static esp_err_t wifi_init_station(void)
{
    if (strcmp(ELECTR_HOME_SSID, "YOUR_WIFI_NAME") == 0) {
        ESP_LOGE(TAG, "Edit main/wifi_secrets.h with your home WiFi SSID and password, then reflash");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL, NULL));

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    wifi_config_t wifi_config = {0};
    strncpy((char *)wifi_config.sta.ssid, ELECTR_HOME_SSID, sizeof(wifi_config.sta.ssid) - 1);
    strncpy((char *)wifi_config.sta.password, ELECTR_HOME_PASS, sizeof(wifi_config.sta.password) - 1);
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    wifi_config.sta.pmf_cfg.capable = true;
    wifi_config.sta.pmf_cfg.required = false;
    wifi_config.sta.failure_retry_cnt = 10;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
    ESP_ERROR_CHECK(esp_wifi_set_max_tx_power(WIFI_TX_POWER));

    ESP_LOGI(TAG, "Connecting to home WiFi \"%s\"…", ELECTR_HOME_SSID);
    return ESP_OK;
}

esp_err_t wifi_ctrl_start(void)
{
    return wifi_init_station();
}
