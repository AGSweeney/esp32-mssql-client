idf_component_register(SRCS "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES ESP32_MSSQLClient sql_credentials web_server driver
                    PRIV_REQUIRES nvs_flash esp_wifi esp_netif esp_event mbedtls)

