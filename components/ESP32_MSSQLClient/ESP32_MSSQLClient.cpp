/*
 * ESP32 MSSQL Client Library Implementation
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
 * 
 * This library uses the tdslite library (MIT License) by mkg <me@mustafagilor.com>
 * See components/tdslite/LICENSE.md for the full tdslite license.
 */

#include "ESP32_MSSQLClient.h"
#include "ESP32NetworkClient.hpp"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>

// Include tdslite headers (paths set in CMakeLists.txt)
#include <tdslite/tdslite.hpp>
#include <tdslite-net/arduino/tdsl_netimpl_arduino.hpp>
#include <tdslite/util/tdsl_string_view.hpp>

using namespace tdsl;

static const char *TAG = "ESP32_MSSQLClient";

// Type alias for the driver
using tds_driver_type = driver<net::tdsl_netimpl_arduino<ESP32NetworkClient>>;

// C++ implementation structure
struct esp32_mssql_client_impl {
    esp32_mssql_client_t* c_api;
    tds_driver_type* tds_driver;
    tdsl::uint8_t* network_buffer;
    size_t buffer_size;
    bool connected;
};

// Global buffer for tdslite (4KB should be enough)
#define TDSLITE_BUFFER_SIZE 4096

extern "C" {

esp32_mssql_client_t* esp32_mssql_client_create(const char* server, uint16_t port) {
    esp32_mssql_client_t* client = (esp32_mssql_client_t*)calloc(1, sizeof(esp32_mssql_client_t));
    if (!client) {
        ESP_LOGE(TAG, "Failed to allocate client structure");
        return NULL;
    }

    client->server_host = strdup(server);
    if (!client->server_host) {
        free(client);
        return NULL;
    }

    client->server_port = port;
    client->timeout_ms = 10000;
    client->use_ssl = false;
    client->connected = false;

    esp32_mssql_client_impl* impl = new esp32_mssql_client_impl();
    if (!impl) {
        free((void*)client->server_host);
        free(client);
        return NULL;
    }

    impl->c_api = client;
    impl->connected = false;
    impl->buffer_size = TDSLITE_BUFFER_SIZE;
    impl->network_buffer = (tdsl::uint8_t*)malloc(impl->buffer_size);
    if (!impl->network_buffer) {
        delete impl;
        free((void*)client->server_host);
        free(client);
        return NULL;
    }

    // Create tdslite driver - use array reference constructor
    // Cast the malloc'd buffer to an array reference
    typedef tdsl::uint8_t buffer_array_t[TDSLITE_BUFFER_SIZE];
    buffer_array_t& buf_ref = *reinterpret_cast<buffer_array_t*>(impl->network_buffer);
    impl->tds_driver = new tds_driver_type(buf_ref);

    // Store implementation pointer in a way we can retrieve it
    // We'll use a hack: store it in the socket_fd field (which we don't use)
    client->socket_fd = (int)(intptr_t)impl;

    return client;
}

void esp32_mssql_client_destroy(esp32_mssql_client_t* client) {
    if (!client) return;

    esp32_mssql_client_impl* impl = (esp32_mssql_client_impl*)(intptr_t)client->socket_fd;
    if (impl) {
        if (impl->tds_driver) {
            delete impl->tds_driver;
        }
        if (impl->network_buffer) {
            free(impl->network_buffer);
        }
        delete impl;
    }

    if (client->server_host) {
        free((void*)client->server_host);
    }
    free(client);
}

void esp32_mssql_client_set_use_ssl(esp32_mssql_client_t* client, bool use_ssl) {
    if (client) {
        client->use_ssl = use_ssl;
        ESP_LOGW(TAG, "SSL support not yet implemented with tdslite");
    }
}

void esp32_mssql_client_set_timeout(esp32_mssql_client_t* client, uint32_t timeout_ms) {
    if (client) {
        client->timeout_ms = timeout_ms;
    }
}

esp_err_t esp32_mssql_client_connect(esp32_mssql_client_t* client, const char* database,
                                  const char* username, const char* password) {
    if (!client) return ESP_ERR_INVALID_ARG;

    esp32_mssql_client_impl* impl = (esp32_mssql_client_impl*)(intptr_t)client->socket_fd;
    if (!impl || !impl->tds_driver) {
        ESP_LOGE(TAG, "Invalid client implementation");
        return ESP_ERR_INVALID_STATE;
    }

    if (impl->connected) {
        ESP_LOGW(TAG, "Already connected, disconnecting first");
        esp32_mssql_client_disconnect(client);
    }

    if (!username || strlen(username) == 0) {
        ESP_LOGE(TAG, "Username is empty");
        return ESP_ERR_INVALID_ARG;
    }
    if (!password || strlen(password) == 0) {
        ESP_LOGE(TAG, "Password is empty");
        return ESP_ERR_INVALID_ARG;
    }
    if (!database || strlen(database) == 0) {
        ESP_LOGE(TAG, "Database name is empty");
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "Attempting connection with:");
    ESP_LOGI(TAG, "  Server: %s:%d", client->server_host, client->server_port);
    ESP_LOGI(TAG, "  Database: %s", database);
    ESP_LOGI(TAG, "  Username: %s", username);
    ESP_LOGI(TAG, "  Password length: %zu", strlen(password));

    tds_driver_type::connection_parameters params;
    params.server_name = string_view(client->server_host, (uint32_t)strlen(client->server_host));
    params.port = client->server_port;
    params.user_name = string_view(username, (uint32_t)strlen(username));
    params.password = string_view(password, (uint32_t)strlen(password));
    params.app_name = string_view("ESP32-MSSQL-Client", 18);
    params.db_name = string_view(database, (uint32_t)strlen(database));
    params.conn_retry_count = 5;
    params.conn_retry_delay_ms = 2000;

    auto result = impl->tds_driver->connect(params);
    if (result != tds_driver_type::e_driver_error_code::success) {
        ESP_LOGE(TAG, "Connection failed with error code: %d", (int)result);
        return ESP_FAIL;
    }

    impl->connected = true;
    client->connected = true;
    return ESP_OK;
}

void esp32_mssql_client_disconnect(esp32_mssql_client_t* client) {
    if (!client) return;

    esp32_mssql_client_impl* impl = (esp32_mssql_client_impl*)(intptr_t)client->socket_fd;
    if (impl && impl->tds_driver) {
        // tdslite driver destructor handles cleanup, but we can mark as disconnected
        impl->connected = false;
        client->connected = false;
    }
}

bool esp32_mssql_client_is_connected(esp32_mssql_client_t* client) {
    if (!client) return false;
    return client->connected;
}

esp_err_t esp32_mssql_client_execute_query(esp32_mssql_client_t* client, const char* query) {
    if (!client) return ESP_ERR_INVALID_ARG;
    if (!client->connected) {
        ESP_LOGE(TAG, "Not connected");
        return ESP_ERR_INVALID_STATE;
    }

    esp32_mssql_client_impl* impl = (esp32_mssql_client_impl*)(intptr_t)client->socket_fd;
    if (!impl || !impl->tds_driver) {
        ESP_LOGE(TAG, "Invalid client implementation");
        return ESP_ERR_INVALID_STATE;
    }

    string_view query_sv(query, (uint32_t)strlen(query));
    impl->tds_driver->execute_query(query_sv, nullptr, nullptr);

    return ESP_OK;
}

}

