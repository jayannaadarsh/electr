idf_component_register(SRCS "main.c"
                            "motor.c"
                            "safety.c"
                            "cmd.c"
                            "wifi_ctrl.c"
                            "bt_spp.c"
                    INCLUDE_DIRS "."
                    EMBED_FILES "web_ui.html"
                    REQUIRES nvs_flash bt esp_driver_gpio esp_driver_ledc
                             esp_wifi esp_netif esp_event esp_http_server mdns esp_coex)
