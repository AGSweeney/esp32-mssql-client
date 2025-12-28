/*
 * ESP32 Network Client Implementation for tdslite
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

#pragma once

#include <lwip/sockets.h>
#include <lwip/netdb.h>
#include <netinet/tcp.h>
#include <sys/ioctl.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

/**
 * ESP32 Network Client compatible with Arduino EthernetClient interface
 * for use with tdslite
 */
class ESP32NetworkClient {
private:
    int sock_fd;
    bool connected_state;

public:
    ESP32NetworkClient() : sock_fd(-1), connected_state(false) {}

    int connect(const char* host, uint16_t port) {
        if (connected_state) {
            return 1;
        }

        struct hostent* server = gethostbyname(host);
        if (server == NULL) {
            return 0;
        }

        sock_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (sock_fd < 0) {
            return 0;
        }

        struct sockaddr_in serv_addr;
        memset(&serv_addr, 0, sizeof(serv_addr));
        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(port);
        memcpy(&serv_addr.sin_addr.s_addr, server->h_addr, server->h_length);

        int opt = 1;
        setsockopt(sock_fd, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));

        if (::connect(sock_fd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
            close(sock_fd);
            sock_fd = -1;
            return 0;
        }

        connected_state = true;
        return 1;
    }

    void disconnect() {
        if (sock_fd >= 0) {
            close(sock_fd);
            sock_fd = -1;
        }
        connected_state = false;
    }

    size_t write(const unsigned char* buf, size_t size) {
        if (!is_connected()) return 0;
        int sent = send(sock_fd, buf, size, 0);
        if (sent < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return 0;
            }
            disconnect();
            return 0;
        }
        return sent;
    }

    int read(unsigned char* buf, unsigned long amount) {
        if (!is_connected()) return 0;
        
        u_long avail = 0;
        ioctl(sock_fd, FIONREAD, &avail);
        if (avail == 0) {
            return -1;
        }
        
        int ret = recv(sock_fd, buf, (avail < amount) ? avail : amount, 0);
        
        if (ret == 0) {
            return 0;
        }
        if (ret < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return -1;
            }
            return 0;
        }
        
        int got = ret;
        while (got < (int)amount) {
            ret = recv(sock_fd, buf + got, amount - got, 0);
            if (ret <= 0) {
                if (ret == 0) {
                    return got > 0 ? got : 0;
                }
                return got > 0 ? got : -1;
            }
            got += ret;
        }
        return got;
    }

    int available() {
        if (!is_connected()) return 0;
        u_long avail = 0;
        ioctl(sock_fd, FIONREAD, &avail);
        return (int)avail;
    }

    void stop() {
        disconnect();
    }

    void flush() {
    }

    bool is_connected() const {
        return connected_state && sock_fd >= 0;
    }

    uint8_t connected() {
        return is_connected() ? 1 : 0;
    }
};

static inline unsigned long millis() {
    return (unsigned long)(esp_timer_get_time() / 1000);
}

static inline void delay(unsigned long ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}

