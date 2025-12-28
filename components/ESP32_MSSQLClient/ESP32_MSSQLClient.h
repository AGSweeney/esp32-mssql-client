/*
 * ESP32 MSSQL Client Library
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

#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct esp32_mssql_client {
    const char* server_host;
    uint16_t    server_port;
    int         socket_fd;  // Used internally to store implementation pointer

    bool        use_ssl;    // Reserved for future TLS support
    bool        connected;
    uint32_t    timeout_ms;
} esp32_mssql_client_t;

esp32_mssql_client_t* esp32_mssql_client_create(const char* server, uint16_t port);
void esp32_mssql_client_destroy(esp32_mssql_client_t* client);

void esp32_mssql_client_set_use_ssl(esp32_mssql_client_t* client, bool use_ssl);
void esp32_mssql_client_set_timeout(esp32_mssql_client_t* client, uint32_t timeout_ms);

esp_err_t esp32_mssql_client_connect(esp32_mssql_client_t* client, const char* database,
                                  const char* username, const char* password);
void      esp32_mssql_client_disconnect(esp32_mssql_client_t* client);
bool      esp32_mssql_client_is_connected(esp32_mssql_client_t* client);

esp_err_t esp32_mssql_client_execute_query(esp32_mssql_client_t* client, const char* query);

#ifdef __cplusplus
}
#endif

