idf_component_register(SRCS "web_server.c"
                    INCLUDE_DIRS "."
                    REQUIRES esp_http_server sql_credentials ESP32_MSSQLClient
                    PRIV_REQUIRES esp_netif esp_system freertos nvs_flash)

