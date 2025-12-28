/*
 * SQL Credentials Management Component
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

#ifndef SQL_CREDENTIALS_H
#define SQL_CREDENTIALS_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#define SQL_CRED_MAX_LEN 128

typedef struct {
    char server[SQL_CRED_MAX_LEN];
    uint16_t port;
    char database[SQL_CRED_MAX_LEN];
    char username[SQL_CRED_MAX_LEN];
    char password[SQL_CRED_MAX_LEN];
    bool is_valid;
} sql_credentials_t;

esp_err_t sql_credentials_load(sql_credentials_t* creds);
esp_err_t sql_credentials_save(const sql_credentials_t* creds);
esp_err_t sql_credentials_clear(void);
bool sql_credentials_is_valid(const sql_credentials_t* creds);

#endif

