/*
 * Web Server Component for SQL Credential Configuration - Implementation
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

#include "web_server.h"
#include "sql_credentials.h"
#include "ESP32_MSSQLClient.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static const char *TAG = "web_server";
static httpd_handle_t server_handle = NULL;
static TaskHandle_t reboot_task_handle = NULL;
static SemaphoreHandle_t server_mutex = NULL;

static void reboot_task(void *pvParameters) {
    vTaskDelay(pdMS_TO_TICKS(3000));
    ESP_LOGI(TAG, "Rebooting device after credential save...");
    vTaskDelay(pdMS_TO_TICKS(500));
    reboot_task_handle = NULL;  // Clear before reboot
    esp_restart();
    vTaskDelete(NULL);
}

static const char html_page[] =
"<html><head><meta charset=UTF-8><title>SQL Config</title>"
"<style>"
"body{font-family:Arial;background:#f5f5f5;padding:20px;max-width:400px;margin:0 auto}"
".c{background:#fff;border-radius:4px;padding:20px;box-shadow:0 2px 5px rgba(0,0,0,.1)}"
"h1{font-size:20px;margin:0 0 10px 0}"
".f{margin:15px 0}"
"label{display:block;margin-bottom:5px;font-weight:bold}"
"input{width:100%;padding:8px;border:1px solid #ddd;border-radius:3px;box-sizing:border-box}"
"input:focus{border-color:#4CAF50;outline:none}"
"button{width:100%;padding:10px;border:none;border-radius:3px;color:#fff;font-weight:bold;cursor:pointer;margin:5px 0}"
".t{background:#2196F3}"
".s{background:#4CAF50}"
".x{background:#f44336}"
"#m{margin-top:15px;padding:10px;border-radius:3px;display:none}"
".ok{background:#d4edda;color:#155724;border:1px solid #c3e6cb}"
".err{background:#f8d7da;color:#721c24;border:1px solid #f5c6cb}"
"</style>"
"</head><body><div class=c>"
"<h1>MSSQL Server Configuration</h1>"
"<form id=f>"
"<div class=f><label>Server:</label><input type=text name=server required></div>"
"<div class=f><label>Port:</label><input type=number name=port value=1433 required></div>"
"<div class=f><label>Database:</label><input type=text name=database required></div>"
"<div class=f><label>Username:</label><input type=text name=username required></div>"
"<div class=f><label>Password:</label><input type=password name=password required></div>"
"<button type=button class=t onclick=tc()>Test</button>"
"<button type=submit class=s>Save</button>"
"</form>"
"<button class=x onclick=cc()>Clear</button>"
"<div id=m></div></div>"
"<script>"
"var f=document.getElementById('f'),m=document.getElementById('m');"
"f.onsubmit=function(e){"
"e.preventDefault();"
"var d=new FormData(this);"
"fetch('/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(d)})"
".then(function(r){return r.ok?r.json():Promise.reject('HTTP '+r.status);})"
".then(function(d){m.className=d.success?'ok':'err';m.textContent=d.message;m.style.display='block';if(d.success&&d.reboot){var c=3;var i=setInterval(function(){m.textContent='Credentials saved. Rebooting in '+c+' seconds...';if(--c<0){clearInterval(i);m.textContent='Rebooting now...';}},1000);}else if(d.success){setTimeout(function(){location.reload();},2000);}});"
"};"
"function tc(){"
"var d=new FormData(f);"
"m.className='';m.textContent='Testing...';m.style.display='block';"
"fetch('/test',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(d)})"
".then(function(r){return r.ok?r.json():Promise.reject('HTTP '+r.status);})"
".then(function(d){m.className=d.success?'ok':'err';m.textContent=d.message;});"
"}"
"function cc(){"
"if(confirm('Clear credentials?')){"
"fetch('/clear',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'}})"
".then(function(r){return r.ok?r.json():Promise.reject('HTTP '+r.status);})"
".then(function(d){m.className=d.success?'ok':'err';m.textContent=d.message;m.style.display='block';});"
"}"
"}"
"</script></body></html>"
"</body>"
"</html>";

static esp_err_t root_get_handler(httpd_req_t *req) {
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, html_page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static esp_err_t save_post_handler(httpd_req_t *req) {
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "POST, GET, OPTIONS");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    
    size_t content_len = req->content_len;
    if (content_len == 0 || content_len > 1024) {
        if (content_len == 0) {
            ESP_LOGW(TAG, "Content-Length is 0, using buffer size");
            content_len = 1024;
        } else {
            ESP_LOGW(TAG, "Content-Length too large: %zu, limiting to 1024", content_len);
            content_len = 1024;
        }
    }
    
    if (content_len > 512) {
        ESP_LOGE(TAG, "POST data too large: %zu", content_len);
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_send(req, NULL, 0);
        return ESP_FAIL;
    }
    
    char content[513] = {0};
    int ret = httpd_req_recv(req, content, content_len);
    
    if (ret <= 0) {
        ESP_LOGE(TAG, "Failed to receive POST data: %d", ret);
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        } else {
            httpd_resp_send_500(req);
        }
        return ESP_FAIL;
    }
    
    content[ret] = '\0';
    ESP_LOGI(TAG, "Received POST data (%d bytes)", ret);
    
    sql_credentials_t creds = {0};
    bool has_server = false, has_port = false, has_database = false;
    bool has_username = false, has_password = false;
    
    char *saveptr;
    char *token = strtok_r(content, "&", &saveptr);
    while (token != NULL) {
        char *eq = strchr(token, '=');
        if (eq != NULL) {
            *eq = '\0';
            char *key = token;
            char *value = eq + 1;
            
            int len = strlen(value);
            for (int i = 0; i < len; i++) {
                if (value[i] == '+') value[i] = ' ';
            }
            
            char decoded[129];
            int j = 0;
            for (int i = 0; i < len && j < sizeof(decoded) - 1; i++) {
                if (value[i] == '%' && i + 2 < len) {
                    char hex[3] = {value[i+1], value[i+2], '\0'};
                    decoded[j++] = (char)strtol(hex, NULL, 16);
                    i += 2;
                } else {
                    decoded[j++] = value[i];
                }
            }
            decoded[j] = '\0';
            
            int decoded_len = j;
            while (decoded_len > 0 && (decoded[decoded_len - 1] == ' ' || decoded[decoded_len - 1] == '\t' || decoded[decoded_len - 1] == '\r' || decoded[decoded_len - 1] == '\n')) {
                decoded[--decoded_len] = '\0';
            }
            int start = 0;
            while (start < decoded_len && (decoded[start] == ' ' || decoded[start] == '\t' || decoded[start] == '\r' || decoded[start] == '\n')) {
                start++;
            }
            if (start > 0) {
                memmove(decoded, decoded + start, decoded_len - start + 1);
                decoded_len -= start;
            }
            
            if (strcmp(key, "server") == 0) {
                if (decoded_len > 0) {
                    strncpy(creds.server, decoded, SQL_CRED_MAX_LEN - 1);
                    creds.server[SQL_CRED_MAX_LEN - 1] = '\0';
                    has_server = true;
                }
            } else if (strcmp(key, "port") == 0) {
                creds.port = (uint16_t)atoi(decoded);
                if (creds.port == 0) creds.port = 1433;
                has_port = true;
            } else if (strcmp(key, "database") == 0) {
                if (decoded_len > 0) {
                    strncpy(creds.database, decoded, SQL_CRED_MAX_LEN - 1);
                    creds.database[SQL_CRED_MAX_LEN - 1] = '\0';
                    has_database = true;
                }
            } else if (strcmp(key, "username") == 0) {
                if (decoded_len > 0) {
                    strncpy(creds.username, decoded, SQL_CRED_MAX_LEN - 1);
                    creds.username[SQL_CRED_MAX_LEN - 1] = '\0';
                    has_username = true;
                }
            } else if (strcmp(key, "password") == 0) {
                if (decoded_len > 0) {
                    strncpy(creds.password, decoded, SQL_CRED_MAX_LEN - 1);
                    creds.password[SQL_CRED_MAX_LEN - 1] = '\0';
                    has_password = true;
                }
            }
        }
        token = strtok_r(NULL, "&", &saveptr);
    }
    
    if (!has_server || !has_database || !has_username || !has_password) {
        httpd_resp_set_type(req, "application/json");
        httpd_resp_sendstr(req, "{\"success\":false,\"message\":\"Missing required fields\"}");
        return ESP_FAIL;
    }
    
    if (!has_port) {
        creds.port = 1433;
    }
    
    ESP_LOGI(TAG, "Saving credentials: Server=%s:%d, Database=%s, Username=%s, PasswordLen=%zu", 
             creds.server, creds.port, creds.database, creds.username, strlen(creds.password));
    
    esp_err_t err = sql_credentials_save(&creds);
    
    httpd_resp_set_type(req, "application/json");
    if (err == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(500));
        ESP_LOGI(TAG, "Credentials saved successfully via web interface");
        httpd_resp_sendstr(req, "{\"success\":true,\"message\":\"Credentials saved. Rebooting in 3 seconds...\",\"reboot\":true}");
        
        // Prevent multiple reboot tasks from being created
        if (reboot_task_handle == NULL) {
            if (xTaskCreate(reboot_task, "reboot_task", 2048, NULL, 1, &reboot_task_handle) != pdPASS) {
                ESP_LOGE(TAG, "Failed to create reboot task");
                reboot_task_handle = NULL;
            }
        }
    } else {
        httpd_resp_sendstr(req, "{\"success\":false,\"message\":\"Failed to save credentials\"}");
        ESP_LOGE(TAG, "Failed to save credentials: %s", esp_err_to_name(err));
    }
    
    return ESP_OK;
}

static esp_err_t test_post_handler(httpd_req_t *req) {
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "POST, GET, OPTIONS");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    
    esp32_mssql_client_t* test_client = NULL;
    
    size_t content_len = req->content_len;
    if (content_len == 0 || content_len > 512) {
        if (content_len == 0) {
            content_len = 512;
        } else {
            httpd_resp_set_status(req, "400 Bad Request");
            httpd_resp_send(req, NULL, 0);
            return ESP_FAIL;
        }
    }
    
    char content[513] = {0};
    int ret = httpd_req_recv(req, content, content_len);
    
    if (ret <= 0) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }
    
    content[ret] = '\0';
    
    sql_credentials_t creds = {0};
    bool has_server = false, has_port = false, has_database = false;
    bool has_username = false, has_password = false;
    
    char *saveptr;
    char *token = strtok_r(content, "&", &saveptr);
    while (token != NULL) {
        char *eq = strchr(token, '=');
        if (eq != NULL) {
            *eq = '\0';
            char *key = token;
            char *value = eq + 1;
            
            int len = strlen(value);
            for (int i = 0; i < len; i++) {
                if (value[i] == '+') value[i] = ' ';
            }
            
            char decoded[129];
            int j = 0;
            for (int i = 0; i < len && j < sizeof(decoded) - 1; i++) {
                if (value[i] == '%' && i + 2 < len) {
                    char hex[3] = {value[i+1], value[i+2], '\0'};
                    decoded[j++] = (char)strtol(hex, NULL, 16);
                    i += 2;
                } else {
                    decoded[j++] = value[i];
                }
            }
            decoded[j] = '\0';
            
            int decoded_len = j;
            while (decoded_len > 0 && (decoded[decoded_len - 1] == ' ' || decoded[decoded_len - 1] == '\t' || decoded[decoded_len - 1] == '\r' || decoded[decoded_len - 1] == '\n')) {
                decoded[--decoded_len] = '\0';
            }
            int start = 0;
            while (start < decoded_len && (decoded[start] == ' ' || decoded[start] == '\t' || decoded[start] == '\r' || decoded[start] == '\n')) {
                start++;
            }
            if (start > 0) {
                memmove(decoded, decoded + start, decoded_len - start + 1);
                decoded_len -= start;
            }
            
            if (strcmp(key, "server") == 0) {
                if (decoded_len > 0) {
                    strncpy(creds.server, decoded, SQL_CRED_MAX_LEN - 1);
                    creds.server[SQL_CRED_MAX_LEN - 1] = '\0';
                    has_server = true;
                }
            } else if (strcmp(key, "port") == 0) {
                creds.port = (uint16_t)atoi(decoded);
                if (creds.port == 0) creds.port = 1433;
                has_port = true;
            } else if (strcmp(key, "database") == 0) {
                if (decoded_len > 0) {
                    strncpy(creds.database, decoded, SQL_CRED_MAX_LEN - 1);
                    creds.database[SQL_CRED_MAX_LEN - 1] = '\0';
                    has_database = true;
                }
            } else if (strcmp(key, "username") == 0) {
                if (decoded_len > 0) {
                    strncpy(creds.username, decoded, SQL_CRED_MAX_LEN - 1);
                    creds.username[SQL_CRED_MAX_LEN - 1] = '\0';
                    has_username = true;
                }
            } else if (strcmp(key, "password") == 0) {
                if (decoded_len > 0) {
                    strncpy(creds.password, decoded, SQL_CRED_MAX_LEN - 1);
                    creds.password[SQL_CRED_MAX_LEN - 1] = '\0';
                    has_password = true;
                }
            }
        }
        token = strtok_r(NULL, "&", &saveptr);
    }
    
    if (!has_server || !has_database || !has_username || !has_password) {
        httpd_resp_set_type(req, "application/json");
        httpd_resp_sendstr(req, "{\"success\":false,\"message\":\"Missing required fields\"}");
        return ESP_FAIL;
    }
    
    if (!has_port) {
        creds.port = 1433;
    }
    
    ESP_LOGI(TAG, "Testing connection to %s:%d", creds.server, creds.port);
    
    esp_netif_ip_info_t ip_info;
    esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (netif == NULL || esp_netif_get_ip_info(netif, &ip_info) != ESP_OK || ip_info.ip.addr == 0) {
        httpd_resp_set_type(req, "application/json");
        httpd_resp_sendstr(req, "{\"success\":false,\"message\":\"Network not ready. Please wait a few seconds.\"}");
        return ESP_OK;
    }
    
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    test_client = esp32_mssql_client_create(creds.server, creds.port);
    if (test_client == NULL) {
        httpd_resp_set_type(req, "application/json");
        httpd_resp_sendstr(req, "{\"success\":false,\"message\":\"Failed to create SQL client\"}");
        return ESP_OK;
    }
    
    esp32_mssql_client_set_timeout(test_client, 30000);
    
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    esp_err_t conn_result = esp32_mssql_client_connect(test_client, creds.database, creds.username, creds.password);
    
    httpd_resp_set_type(req, "application/json");
    if (conn_result == ESP_OK) {
        httpd_resp_sendstr(req, "{\"success\":true,\"message\":\"Connection successful!\"}");
        ESP_LOGI(TAG, "Test connection successful");
        vTaskDelay(pdMS_TO_TICKS(500));
        esp32_mssql_client_disconnect(test_client);
    } else {
        char err_msg[128];
        snprintf(err_msg, sizeof(err_msg), "Connection failed: %s", esp_err_to_name(conn_result));
        httpd_resp_sendstr(req, "{\"success\":false,\"message\":\"Connection failed. Check credentials and network.\"}");
        ESP_LOGW(TAG, "Test connection failed: %s", esp_err_to_name(conn_result));
    }
    
    // Always destroy the test client, even on error paths
    if (test_client != NULL) {
        vTaskDelay(pdMS_TO_TICKS(500));
        esp32_mssql_client_destroy(test_client);
    }
    return ESP_OK;
}

static esp_err_t clear_post_handler(httpd_req_t *req) {
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "POST, GET, OPTIONS");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    
    size_t content_len = req->content_len;
    if (content_len > 0) {
        char buf[64];
        httpd_req_recv(req, buf, content_len > sizeof(buf) ? sizeof(buf) : content_len);
    }
    
    esp_err_t err = sql_credentials_clear();
    
    httpd_resp_set_type(req, "application/json");
    if (err == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(500));
        ESP_LOGI(TAG, "Credentials cleared via web interface");
        httpd_resp_sendstr(req, "{\"success\":true,\"message\":\"Credentials cleared. Rebooting in 3 seconds...\",\"reboot\":true}");
        
        // Prevent multiple reboot tasks from being created
        if (reboot_task_handle == NULL) {
            if (xTaskCreate(reboot_task, "reboot_task", 2048, NULL, 1, &reboot_task_handle) != pdPASS) {
                ESP_LOGE(TAG, "Failed to create reboot task");
                reboot_task_handle = NULL;
            }
        }
    } else {
        httpd_resp_sendstr(req, "{\"success\":false,\"message\":\"Failed to clear credentials\"}");
    }
    
    return ESP_OK;
}

static esp_err_t options_handler(httpd_req_t *req) {
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "POST, GET, OPTIONS");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

esp_err_t web_server_start(void) {
    // Create mutex if it doesn't exist (thread-safe initialization)
    if (server_mutex == NULL) {
        server_mutex = xSemaphoreCreateMutex();
        if (server_mutex == NULL) {
            ESP_LOGE(TAG, "Failed to create server mutex");
            return ESP_ERR_NO_MEM;
        }
    }
    
    if (xSemaphoreTake(server_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
        ESP_LOGE(TAG, "Failed to acquire server mutex");
        return ESP_ERR_TIMEOUT;
    }
    
    if (server_handle != NULL) {
        xSemaphoreGive(server_mutex);
        ESP_LOGW(TAG, "Web server already started");
        return ESP_OK;
    }
    
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 10;
    config.max_resp_headers = 8;
    config.task_priority = 5;
    config.stack_size = 8192;
    
    esp_err_t err = httpd_start(&server_handle, &config);
    if (err != ESP_OK) {
        xSemaphoreGive(server_mutex);
        ESP_LOGE(TAG, "Failed to start web server: %s", esp_err_to_name(err));
        return err;
    }
    
    httpd_uri_t root_uri = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = root_get_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server_handle, &root_uri);
    
    httpd_uri_t save_uri = {
        .uri = "/save",
        .method = HTTP_POST,
        .handler = save_post_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server_handle, &save_uri);
    
    httpd_uri_t test_uri = {
        .uri = "/test",
        .method = HTTP_POST,
        .handler = test_post_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server_handle, &test_uri);
    
    httpd_uri_t clear_uri = {
        .uri = "/clear",
        .method = HTTP_POST,
        .handler = clear_post_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server_handle, &clear_uri);
    
    httpd_uri_t options_save_uri = {
        .uri = "/save",
        .method = HTTP_OPTIONS,
        .handler = options_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server_handle, &options_save_uri);
    
    httpd_uri_t options_test_uri = {
        .uri = "/test",
        .method = HTTP_OPTIONS,
        .handler = options_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server_handle, &options_test_uri);
    
    httpd_uri_t options_clear_uri = {
        .uri = "/clear",
        .method = HTTP_OPTIONS,
        .handler = options_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server_handle, &options_clear_uri);
    
    esp_netif_ip_info_t ip_info;
    esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (netif != NULL && esp_netif_get_ip_info(netif, &ip_info) == ESP_OK) {
        ESP_LOGI(TAG, "Web server started at http://" IPSTR, IP2STR(&ip_info.ip));
    } else {
        ESP_LOGI(TAG, "Web server started");
    }
    
    xSemaphoreGive(server_mutex);
    return ESP_OK;
}

void web_server_stop(void) {
    if (server_mutex != NULL && xSemaphoreTake(server_mutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
        if (server_handle != NULL) {
            httpd_stop(server_handle);
            server_handle = NULL;
            ESP_LOGI(TAG, "Web server stopped");
        }
        xSemaphoreGive(server_mutex);
    } else if (server_handle != NULL) {
        // Fallback if mutex fails
        httpd_stop(server_handle);
        server_handle = NULL;
        ESP_LOGI(TAG, "Web server stopped (mutex timeout)");
    }
}

