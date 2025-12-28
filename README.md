# ESP32 MSSQL Client

A complete ESP-IDF application for connecting ESP32 devices to Microsoft SQL Server with a web-based configuration interface.

**Author:** Adam G. Sweeney <agsweeney@gmail.com>  
**License:** MIT License (see [LICENSE](LICENSE) for details)

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Architecture](#architecture)
- [Prerequisites](#prerequisites)
- [Installation](#installation)
- [Configuration](#configuration)
- [Usage](#usage)
- [API Documentation](#api-documentation)
- [Components](#components)
- [Security](#security)
- [Troubleshooting](#troubleshooting)
- [Contributing](#contributing)
- [License](#license)
- [Acknowledgments](#acknowledgments)

## Overview

This project provides a complete solution for ESP32 devices to connect to Microsoft SQL Server databases. It includes:

- **ESP32_MSSQLClient**: A C/C++ client library wrapping the tdslite TDS protocol implementation
- **sql_credentials**: NVS-based credential storage with password obfuscation
- **web_server**: HTTP server with web UI for configuring SQL credentials
- **Main Application**: Example application demonstrating WiFi connection, credential management, and SQL operations

The application automatically starts a web server when SQL credentials are not configured, allowing easy setup via a web browser.

## Features

- ✅ Direct connection to Microsoft SQL Server (MSSQL)
- ✅ Web-based credential configuration UI
- ✅ Secure credential storage in NVS (Non-Volatile Storage)
- ✅ Password obfuscation in storage
- ✅ Test connection functionality without saving credentials
- ✅ Automatic reconnection handling
- ✅ Thread-safe web server implementation
- ✅ WiFi integration with automatic reconnection
- ✅ Comprehensive error handling and logging
- ✅ ESP-IDF v5.x compatible

## Architecture

```
┌─────────────────────────────────────────┐
│          Main Application               │
│  (WiFi, Web Server, SQL Operations)    │
└──────────────┬──────────────────────────┘
               │
       ┌───────┴────────┐
       │                │
┌──────▼─────┐  ┌──────▼────────┐
│ Web Server │  │SQL Credentials│
│ Component  │  │  Component    │
└──────┬─────┘  └───────┬───────┘
       │                │
       └───────┬────────┘
               │
       ┌───────▼──────────┐
       │ ESP32_MSSQLClient│
       │    Component     │
       └───────┬──────────┘
               │
       ┌───────▼──────────┐
       │   tdslite        │
       │  (TDS Protocol)  │
       └──────────────────┘
```

### Component Overview

- **main/main.c**: Main application entry point, handles WiFi, credential loading, and SQL operations
- **components/ESP32_MSSQLClient**: C++ wrapper around tdslite providing C API
- **components/sql_credentials**: Credential storage and management using ESP-IDF NVS
- **components/web_server**: HTTP server with web UI for credential configuration
- **components/tdslite**: Third-party TDS protocol implementation (MIT License)

## Prerequisites

- **ESP-IDF v5.0 or later** - [Installation Guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/)
- **ESP32 development board** (ESP32, ESP32-S2, ESP32-S3, ESP32-C3, etc.)
- **Microsoft SQL Server** with TCP/IP enabled (default port 1433)
- **WiFi network** for device connectivity
- **C/C++ development environment** (VS Code, Eclipse, etc.) recommended

## Installation

1. **Clone the repository:**
   ```bash
   git clone <repository-url>
   cd MSSQL-ESP
   ```

2. **Set up ESP-IDF:**
   ```bash
   . $HOME/esp/esp-idf/export.sh  # Adjust path to your ESP-IDF installation
   ```

3. **Configure WiFi credentials:**
   Edit `main/main.c` and update:
   ```c
   #define WIFI_SSID      "YourWiFiSSID"
   #define WIFI_PASS      "YourWiFiPassword"
   ```

4. **Configure partition table (optional):**
   The default partition table should work, but you can customize it in `partitions.csv` if needed.

5. **Build the project:**
   ```bash
   idf.py build
   ```

6. **Flash to device:**
   ```bash
   idf.py -p /dev/ttyUSB0 flash monitor  # Adjust serial port as needed
   ```

## Configuration

### Initial Setup via Web UI

1. Flash the application to your ESP32
2. Connect the device to WiFi (configured in `main/main.c`)
3. Wait for the device to start and connect to WiFi
4. Check serial monitor for the web server IP address:
   ```
   I (1234) web_server: Web server started at http://192.168.1.100
   ```
5. Open the IP address in a web browser
6. Fill in SQL Server credentials:
   - **Server**: SQL Server hostname or IP address
   - **Port**: Default 1433
   - **Database**: Target database name
   - **Username**: SQL Server authentication username
   - **Password**: SQL Server authentication password
7. Click **Test** to verify connection (optional)
8. Click **Save** to store credentials
9. Device will reboot automatically after saving

![Web UI Configuration](images/WebUIConnectionEditing.png)

*Web UI for configuring SQL Server credentials*

### Manual Configuration (Programmatic)

You can also configure credentials programmatically:

```c
#include "sql_credentials.h"

sql_credentials_t creds = {
    .server = "192.168.1.50",
    .port = 1433,
    .database = "MyDatabase",
    .username = "sa",
    .password = "YourPassword",
    .is_valid = false
};

esp_err_t err = sql_credentials_save(&creds);
if (err == ESP_OK) {
    ESP_LOGI("APP", "Credentials saved successfully");
}
```

## Usage

### Basic SQL Operations

After credentials are configured, the device will automatically:
1. Load credentials from NVS on boot
2. Connect to SQL Server
3. Create a `SensorData` table (if it doesn't exist)
4. Periodically insert sensor readings

![Database Data](images/database_data.png)

*Example sensor data in SQL Server database*

### Custom SQL Queries

You can modify `main/main.c` to execute your own queries:

```c
esp32_mssql_client_t* client = esp32_mssql_client_create("192.168.1.50", 1433);
esp32_mssql_client_set_timeout(client, 30000);
esp32_mssql_client_connect(client, "MyDatabase", "username", "password");

// Execute INSERT query
esp32_mssql_client_execute_query(client, 
    "INSERT INTO MyTable (column1, column2) VALUES ('value1', 'value2')");

// Execute UPDATE query
esp32_mssql_client_execute_query(client,
    "UPDATE MyTable SET column1 = 'newvalue' WHERE id = 1");

// Execute DELETE query
esp32_mssql_client_execute_query(client,
    "DELETE FROM MyTable WHERE id = 1");

esp32_mssql_client_disconnect(client);
esp32_mssql_client_destroy(client);
```

## API Documentation

### ESP32_MSSQLClient API

#### `esp32_mssql_client_create()`
Create a new MSSQL client instance.

```c
esp32_mssql_client_t* esp32_mssql_client_create(const char* server, uint16_t port);
```

**Parameters:**
- `server`: SQL Server hostname or IP address
- `port`: SQL Server port (typically 1433)

**Returns:** Client handle on success, `NULL` on failure

#### `esp32_mssql_client_connect()`
Connect to SQL Server with credentials.

```c
esp_err_t esp32_mssql_client_connect(
    esp32_mssql_client_t* client,
    const char* database,
    const char* username,
    const char* password
);
```

**Parameters:**
- `client`: Client handle from `esp32_mssql_client_create()`
- `database`: Target database name
- `username`: SQL Server authentication username
- `password`: SQL Server authentication password

**Returns:** `ESP_OK` on success, error code on failure

#### `esp32_mssql_client_execute_query()`
Execute a SQL query (INSERT, UPDATE, DELETE, DDL statements).

```c
esp_err_t esp32_mssql_client_execute_query(
    esp32_mssql_client_t* client,
    const char* query
);
```

**Note:** This function does NOT return result sets. Use only for INSERT, UPDATE, DELETE, and DDL statements.

#### `esp32_mssql_client_set_timeout()`
Set connection and operation timeout.

```c
void esp32_mssql_client_set_timeout(esp32_mssql_client_t* client, uint32_t timeout_ms);
```

#### `esp32_mssql_client_is_connected()`
Check if client is currently connected.

```c
bool esp32_mssql_client_is_connected(esp32_mssql_client_t* client);
```

#### `esp32_mssql_client_disconnect()`
Disconnect from SQL Server.

```c
void esp32_mssql_client_disconnect(esp32_mssql_client_t* client);
```

#### `esp32_mssql_client_destroy()`
Destroy client instance and free resources.

```c
void esp32_mssql_client_destroy(esp32_mssql_client_t* client);
```

### SQL Credentials API

#### `sql_credentials_load()`
Load credentials from NVS.

```c
esp_err_t sql_credentials_load(sql_credentials_t* creds);
```

#### `sql_credentials_save()`
Save credentials to NVS.

```c
esp_err_t sql_credentials_save(const sql_credentials_t* creds);
```

#### `sql_credentials_clear()`
Clear all stored credentials.

```c
esp_err_t sql_credentials_clear(void);
```

#### `sql_credentials_is_valid()`
Validate credential structure.

```c
bool sql_credentials_is_valid(const sql_credentials_t* creds);
```

### Web Server API

#### `web_server_start()`
Start the HTTP web server.

```c
esp_err_t web_server_start(void);
```

#### `web_server_stop()`
Stop the HTTP web server.

```c
void web_server_stop(void);
```

## Components

### ESP32_MSSQLClient Component

**Location:** `components/ESP32_MSSQLClient/`

Wraps the tdslite library to provide a C API for SQL Server connectivity. Handles:
- Connection management
- Query execution
- Error handling
- Network buffer management

### sql_credentials Component

**Location:** `components/sql_credentials/`

Manages SQL Server credentials using ESP-IDF NVS:
- Stores server, port, database, username, password
- Password obfuscation using XOR cipher
- Validation and loading utilities

### web_server Component

**Location:** `components/web_server/`

HTTP server providing web-based configuration:
- RESTful endpoints: `/save`, `/clear`, `/test`
- HTML/CSS/JavaScript UI
- CORS support for cross-origin requests
- Thread-safe server handle management

## Security

### Password Storage

Passwords are obfuscated before storage in NVS using a simple XOR cipher. This provides:
- **NOT encryption** - Passwords are obfuscated, not encrypted
- Basic protection against casual inspection of NVS contents
- For production use, consider implementing proper encryption

### Network Security

- The web server runs on the local network only (not exposed to internet)
- No authentication on web UI (assumes trusted local network)
- For production, consider:
  - Adding HTTP authentication
  - Using HTTPS/TLS
  - Implementing rate limiting

### SQL Injection

- The example code uses `snprintf()` for query construction
- Current implementation is safe for constant values
- For user input, implement parameterized queries (not currently supported by this client)

## Troubleshooting

### Connection Issues

**Problem:** Connection fails with `ESP_FAIL`

**Solutions:**
1. Verify SQL Server TCP/IP is enabled in SQL Server Configuration Manager
2. Check firewall allows port 1433
3. Verify SQL Server is accessible from your network
4. Test connection using `sqlcmd` from the same network
5. Ensure SQL Server Browser service is running (for named instances)
6. Check credentials are correct

**Problem:** Connection timeout

**Solutions:**
1. Increase timeout: `esp32_mssql_client_set_timeout(client, 30000)`
2. Check network latency
3. Verify SQL Server is not overloaded
4. Check for network packet loss

### WiFi Issues

**Problem:** WiFi connection fails

**Solutions:**
1. Verify WiFi credentials in `main/main.c`
2. Check signal strength
3. Verify WiFi is connected before calling SQL functions
4. See WiFi initialization in `main/main.c`

### Build Errors

**Problem:** Component not found

**Solutions:**
1. Verify components are in `components/` directory
2. Check `main/CMakeLists.txt` includes required components
3. Run `idf.py fullclean` and rebuild
4. Verify ESP-IDF version is v5.0 or later

**Problem:** Missing dependencies

**Solutions:**
1. These are ESP-IDF core components (mbedtls, lwip, nvs_flash)
2. Ensure ESP-IDF is properly installed
3. Run `idf.py reconfigure`

### Web Server Issues

**Problem:** Web UI not accessible

**Solutions:**
1. Check serial monitor for web server IP address
2. Verify device is connected to WiFi
3. Check firewall/router settings
4. Try accessing from same network as device
5. Check web server logs in serial monitor

**Problem:** "Failed to fetch" errors in browser

**Solutions:**
1. Verify CORS headers are set (should be automatic)
2. Check browser console for detailed errors
3. Verify web server is running (check serial monitor)

### Memory Issues

**Problem:** Out of memory errors

**Solutions:**
1. Reduce query buffer sizes if using very large queries
2. Check available heap: `esp_get_free_heap_size()`
3. Consider using smaller queries or batching operations
4. Increase available memory in partition table if needed

## Contributing

Contributions are welcome! Please:

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Add tests if applicable
5. Submit a pull request

### Code Style

- Follow ESP-IDF coding style guidelines
- Use `ESP_LOG*` macros for logging
- Document all public APIs
- Include license headers in all source files

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

### Third-Party Licenses

#### tdslite
This project uses the [tdslite](https://github.com/mustafagilor/tdslite) library by mkg, licensed under the MIT License. See `components/tdslite/LICENSE.md` for details.

#### ESP-IDF
This project uses ESP-IDF (Espressif IoT Development Framework), licensed under the Apache License 2.0. See [ESP-IDF License](https://github.com/espressif/esp-idf/blob/master/LICENSE) for details.

## Acknowledgments

- **tdslite** by mkg (<me@mustafagilor.com>) - TDS protocol implementation
- **Espressif Systems** - ESP-IDF framework and ESP32 platform
- **Microsoft** - SQL Server and TDS protocol specification

## Contact

**Author:** Adam G. Sweeney  
**Email:** agsweeney@gmail.com

For issues, questions, or contributions, please open an issue on the project repository.

---

**Version:** 1.0.0  
**Last Updated:** January 2025

