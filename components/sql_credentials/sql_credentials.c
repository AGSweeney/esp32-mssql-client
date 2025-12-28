/*
 * SQL Credentials Management Component Implementation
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

#include "sql_credentials.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "sql_credentials";
static const char *NVS_NAMESPACE = "sql_config";
static const char *KEY_SERVER = "sql_server";
static const char *KEY_PORT = "sql_port";
static const char *KEY_DATABASE = "sql_database";
static const char *KEY_USERNAME = "sql_username";
static const char *KEY_PASSWORD = "sql_password";

static void obfuscate_password(const char* input, char* output, size_t max_len) {
    size_t len = strlen(input);
    if (len > max_len - 1) len = max_len - 1;
    for (size_t i = 0; i < len; i++) {
        output[i] = input[i] ^ 0xAA ^ (i & 0xFF);
    }
    output[len] = '\0';
}

static void deobfuscate_password(const char* input, char* output, size_t max_len) {
    size_t len = strlen(input);
    if (len > max_len - 1) len = max_len - 1;
    for (size_t i = 0; i < len; i++) {
        output[i] = input[i] ^ 0xAA ^ (i & 0xFF);
    }
    output[len] = '\0';
}

esp_err_t sql_credentials_load(sql_credentials_t* creds) {
    if (!creds) {
        return ESP_ERR_INVALID_ARG;
    }

    memset(creds, 0, sizeof(sql_credentials_t));
    creds->is_valid = false;

    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to open NVS namespace: %s", esp_err_to_name(err));
        return err;
    }

    size_t required_size = SQL_CRED_MAX_LEN;
    err = nvs_get_str(nvs_handle, KEY_SERVER, creds->server, &required_size);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "Server not found in NVS");
        nvs_close(nvs_handle);
        return err;
    }

    required_size = SQL_CRED_MAX_LEN;
    err = nvs_get_str(nvs_handle, KEY_DATABASE, creds->database, &required_size);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "Database not found in NVS");
        nvs_close(nvs_handle);
        return err;
    }

    required_size = SQL_CRED_MAX_LEN;
    err = nvs_get_str(nvs_handle, KEY_USERNAME, creds->username, &required_size);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "Username not found in NVS");
        nvs_close(nvs_handle);
        return err;
    }

    required_size = SQL_CRED_MAX_LEN;
    char encrypted_password[SQL_CRED_MAX_LEN];
    err = nvs_get_str(nvs_handle, KEY_PASSWORD, encrypted_password, &required_size);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "Password not found in NVS");
        nvs_close(nvs_handle);
        return err;
    }
    deobfuscate_password(encrypted_password, creds->password, SQL_CRED_MAX_LEN);

    err = nvs_get_u16(nvs_handle, KEY_PORT, &creds->port);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "Port not found in NVS, using default 1433");
        creds->port = 1433;
    }

    nvs_close(nvs_handle);

    if (strlen(creds->server) == 0 || strlen(creds->database) == 0 ||
        strlen(creds->username) == 0 || strlen(creds->password) == 0) {
        ESP_LOGW(TAG, "One or more credentials are empty");
        return ESP_ERR_NOT_FOUND;
    }

    creds->is_valid = true;
    ESP_LOGI(TAG, "Credentials loaded successfully");
    return ESP_OK;
}

esp_err_t sql_credentials_save(const sql_credentials_t* creds) {
    if (!creds) {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS namespace: %s", esp_err_to_name(err));
        return err;
    }

    err = nvs_set_str(nvs_handle, KEY_SERVER, creds->server);
    if (err != ESP_OK) {
        nvs_close(nvs_handle);
        return err;
    }

    err = nvs_set_u16(nvs_handle, KEY_PORT, creds->port);
    if (err != ESP_OK) {
        nvs_close(nvs_handle);
        return err;
    }

    err = nvs_set_str(nvs_handle, KEY_DATABASE, creds->database);
    if (err != ESP_OK) {
        nvs_close(nvs_handle);
        return err;
    }

    err = nvs_set_str(nvs_handle, KEY_USERNAME, creds->username);
    if (err != ESP_OK) {
        nvs_close(nvs_handle);
        return err;
    }

    char encrypted_password[SQL_CRED_MAX_LEN];
    obfuscate_password(creds->password, encrypted_password, SQL_CRED_MAX_LEN);
    err = nvs_set_str(nvs_handle, KEY_PASSWORD, encrypted_password);
    if (err != ESP_OK) {
        nvs_close(nvs_handle);
        return err;
    }

    err = nvs_commit(nvs_handle);
    nvs_close(nvs_handle);

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Credentials saved successfully");
    } else {
        ESP_LOGE(TAG, "Failed to commit credentials: %s", esp_err_to_name(err));
    }

    return err;
}

esp_err_t sql_credentials_clear(void) {
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS namespace: %s", esp_err_to_name(err));
        return err;
    }

    nvs_erase_all(nvs_handle);
    err = nvs_commit(nvs_handle);
    nvs_close(nvs_handle);

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Credentials cleared successfully");
    }

    return err;
}

bool sql_credentials_is_valid(const sql_credentials_t* creds) {
    if (!creds) {
        return false;
    }
    return creds->is_valid &&
           strlen(creds->server) > 0 &&
           strlen(creds->database) > 0 &&
           strlen(creds->username) > 0 &&
           strlen(creds->password) > 0 &&
           creds->port > 0;
}

