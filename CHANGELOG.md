# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2025-01-28

### Added
- Initial release of ESP32 MSSQL Client
- ESP32_MSSQLClient component providing C API for SQL Server connectivity
- sql_credentials component for NVS-based credential storage
- web_server component with web UI for credential configuration
- Password obfuscation in NVS storage
- Test connection functionality in web UI
- Automatic reconnection handling
- Thread-safe web server implementation
- Comprehensive documentation (README.md)
- MIT License with proper attribution
- License headers in all source files

### Features
- Direct connection to Microsoft SQL Server via TDS protocol
- Web-based credential configuration interface
- Secure credential storage with password obfuscation
- WiFi integration with automatic reconnection
- Error handling and logging throughout
- Example application demonstrating full workflow

### Security
- Password obfuscation using XOR cipher
- Thread-safe server handle management
- Prevention of duplicate reboot tasks
- Proper resource cleanup on all code paths

### Fixed
- Race conditions in web server component
- Memory leaks in test connection handler
- Resource cleanup issues
- Thread safety improvements

### Dependencies
- ESP-IDF v5.0 or later
- tdslite library (MIT License)
- Microsoft SQL Server with TCP/IP enabled

[1.0.0]: https://github.com/agsweeney/mssql-esp/releases/tag/v1.0.0

