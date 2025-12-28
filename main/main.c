/*
 * ESP32 MSSQL Client Application
 * 
 * Copyright (c) 2025 Adam G. Sweeney <agsweeney@gmail.com>
 * 
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * 
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "lwip/err.h"
#include "lwip/sys.h"
#include "driver/gpio.h"
#include "ESP32_MSSQLClient.h"
#include "sql_credentials.h"
#include "web_server.h"

static const char *TAG = "main";

#define WIFI_SSID      "Sweeney"
#define WIFI_PASS      "0123456789"

#define DEVICE_ID      "ESP32-001"
#define SENSOR_TYPE    "Temperature"

// LED GPIO pin - GPIO 2 is the built-in LED on most ESP32-DevKitC boards
#define LED_GPIO       GPIO_NUM_2

static void led_blink_once(void) {
    // Turn LED on
    gpio_set_level(LED_GPIO, 1);
    vTaskDelay(pdMS_TO_TICKS(100));  // LED on for 100ms
    // Turn LED off
    gpio_set_level(LED_GPIO, 0);
}

static void led_init(void) {
    // Configure GPIO pin as output
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);
    // Start with LED off
    gpio_set_level(LED_GPIO, 0);
    ESP_LOGI(TAG, "LED initialized on GPIO %d", LED_GPIO);
}

static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                              int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "WiFi disconnected, attempting to reconnect...");
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
    }
}

static void wifi_init_sta(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "WiFi initialization finished.");
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    
    ESP_LOGI(TAG, "Initializing LED...");
    led_init();
    
    ESP_LOGI(TAG, "Initializing WiFi...");
    wifi_init_sta();
    
    ESP_LOGI(TAG, "Waiting for WiFi connection...");
    int retry_count = 0;
    bool wifi_connected = false;
    while (retry_count < 30) {
        esp_netif_ip_info_t ip_info;
        esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
        if (netif != NULL && esp_netif_get_ip_info(netif, &ip_info) == ESP_OK) {
            if (ip_info.ip.addr != 0) {
                ESP_LOGI(TAG, "WiFi connected with IP: " IPSTR, IP2STR(&ip_info.ip));
                wifi_connected = true;
                break;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(500));
        retry_count++;
    }
    
    if (!wifi_connected) {
        ESP_LOGE(TAG, "WiFi connection timeout after %d seconds", retry_count / 2);
        return;
    }
    
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    ESP_LOGI(TAG, "Starting web server...");
    esp_err_t web_err = web_server_start();
    if (web_err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start web server: %s", esp_err_to_name(web_err));
    }
    
    sql_credentials_t sql_creds;
    esp_err_t cred_err = sql_credentials_load(&sql_creds);
    
    if (cred_err != ESP_OK || !sql_credentials_is_valid(&sql_creds)) {
        ESP_LOGW(TAG, "SQL credentials not configured or invalid");
        esp_netif_ip_info_t ip_info;
        esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
        if (netif != NULL && esp_netif_get_ip_info(netif, &ip_info) == ESP_OK) {
            ESP_LOGW(TAG, "Please configure SQL credentials via web UI at: http://" IPSTR, IP2STR(&ip_info.ip));
        } else {
            ESP_LOGW(TAG, "Please configure SQL credentials via web UI");
        }
        ESP_LOGW(TAG, "SQL operations will not run until credentials are configured");
        while (1) {
            vTaskDelay(pdMS_TO_TICKS(10000));
        }
        return;
    }
    
    ESP_LOGI(TAG, "SQL credentials loaded from NVS");
    ESP_LOGI(TAG, "Server: %s:%d", sql_creds.server, sql_creds.port);
    ESP_LOGI(TAG, "Database: %s", sql_creds.database);
    ESP_LOGI(TAG, "Username: %s", sql_creds.username);
    ESP_LOGI(TAG, "Password length: %zu characters", strlen(sql_creds.password));
    
    ESP_LOGI(TAG, "Waiting 5 seconds for network to stabilize before SQL connection...");
    vTaskDelay(pdMS_TO_TICKS(5000));
    
    esp32_mssql_client_t* sql_client = NULL;
    bool sql_connected = false;
    
    ESP_LOGI(TAG, "Creating SQL Server client...");
    sql_client = esp32_mssql_client_create(sql_creds.server, sql_creds.port);
    if (sql_client == NULL) {
        ESP_LOGE(TAG, "Failed to create SQL Server client");
        ESP_LOGI(TAG, "Web server remains active for configuration. Retrying SQL connection in background...");
    } else {
        esp32_mssql_client_set_timeout(sql_client, 30000);
        
        ESP_LOGI(TAG, "Connecting to SQL Server...");
        esp_err_t ret = esp32_mssql_client_connect(sql_client, sql_creds.database, sql_creds.username, sql_creds.password);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to connect to SQL Server: %s", esp_err_to_name(ret));
            ESP_LOGI(TAG, "Web server remains active. Will retry SQL connection periodically...");
            sql_connected = false;
        } else {
            ESP_LOGI(TAG, "Connected to SQL Server!");
            sql_connected = true;
            
            ESP_LOGI(TAG, "Creating table...");
            ret = esp32_mssql_client_execute_query(sql_client, 
                "CREATE TABLE IF NOT EXISTS SensorData (id INT IDENTITY(1,1) PRIMARY KEY, timestamp DATETIME DEFAULT GETDATE(), value FLOAT, device_id VARCHAR(50), sensor_type VARCHAR(50))");
            if (ret == ESP_OK) {
                ESP_LOGI(TAG, "Table created or already exists");
            } else {
                ESP_LOGE(TAG, "Failed to create table: %s", esp_err_to_name(ret));
            }
        }
    }
    
    uint32_t sql_retry_counter = 0;
    
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(2000));
        
        if (sql_client == NULL) {
            sql_retry_counter++;
            if (sql_retry_counter >= 30) {
                ESP_LOGI(TAG, "Retrying SQL client creation...");
                sql_client = esp32_mssql_client_create(sql_creds.server, sql_creds.port);
                if (sql_client != NULL) {
                    esp32_mssql_client_set_timeout(sql_client, 30000);
                    sql_retry_counter = 0;
                    ESP_LOGI(TAG, "Attempting SQL Server connection...");
                    esp_err_t ret = esp32_mssql_client_connect(sql_client, sql_creds.database, sql_creds.username, sql_creds.password);
                    if (ret == ESP_OK) {
                        ESP_LOGI(TAG, "Connected to SQL Server!");
                        sql_connected = true;
                    } else {
                        ESP_LOGE(TAG, "Failed to connect: %s", esp_err_to_name(ret));
                        sql_connected = false;
                    }
                }
            }
            continue;
        }
        
        if (!sql_connected) {
            sql_retry_counter++;
            if (sql_retry_counter >= 30) {
                ESP_LOGI(TAG, "Retrying SQL Server connection...");
                esp_err_t cred_err = sql_credentials_load(&sql_creds);
                if (cred_err == ESP_OK && sql_credentials_is_valid(&sql_creds)) {
                    ESP_LOGI(TAG, "Reloaded credentials from NVS");
                } else {
                    ESP_LOGW(TAG, "Failed to reload credentials, using cached values");
                }
                esp_err_t ret = esp32_mssql_client_connect(sql_client, sql_creds.database, sql_creds.username, sql_creds.password);
                if (ret == ESP_OK) {
                    ESP_LOGI(TAG, "Connected to SQL Server!");
                    sql_connected = true;
                    sql_retry_counter = 0;
                    
                    ESP_LOGI(TAG, "Creating table...");
                    ret = esp32_mssql_client_execute_query(sql_client, 
                        "CREATE TABLE IF NOT EXISTS SensorData (id INT IDENTITY(1,1) PRIMARY KEY, timestamp DATETIME DEFAULT GETDATE(), value FLOAT, device_id VARCHAR(50), sensor_type VARCHAR(50))");
                    if (ret == ESP_OK) {
                        ESP_LOGI(TAG, "Table created or already exists");
                    } else {
                        ESP_LOGE(TAG, "Failed to create table: %s", esp_err_to_name(ret));
                    }
                } else {
                    ESP_LOGE(TAG, "Failed to reconnect: %s", esp_err_to_name(ret));
                }
            }
            continue;
        }
        
        if (!esp32_mssql_client_is_connected(sql_client)) {
            ESP_LOGI(TAG, "SQL connection lost, attempting to reconnect...");
            esp_err_t ret = esp32_mssql_client_connect(sql_client, sql_creds.database, sql_creds.username, sql_creds.password);
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "Failed to reconnect: %s", esp_err_to_name(ret));
                sql_connected = false;
                continue;
            }
            ESP_LOGI(TAG, "Reconnected!");
            sql_connected = true;
        }
        
        float sensor_value = (float)(esp_random() % 1000) / 10.0;
        char query[512];
        snprintf(query, sizeof(query), "INSERT INTO SensorData (value, device_id, sensor_type) VALUES (%.2f, '%s', '%s')", 
                 sensor_value, DEVICE_ID, SENSOR_TYPE);
        
        esp_err_t ret = esp32_mssql_client_execute_query(sql_client, query);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to insert data: %s", esp_err_to_name(ret));
            sql_connected = false;
        } else {
            // Blink LED once to indicate successful record write
            led_blink_once();
        }
    }
    
    // This code is unreachable due to infinite loop above, but kept for completeness
    // In case the loop is modified in the future
    if (sql_client != NULL) {
        esp32_mssql_client_disconnect(sql_client);
        esp32_mssql_client_destroy(sql_client);
    }
}

