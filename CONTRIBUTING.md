# Contributing to ESP32 MSSQL Client

Thank you for your interest in contributing to ESP32 MSSQL Client! This document provides guidelines and instructions for contributing.

## Code of Conduct

Be respectful, considerate, and collaborative in all interactions.

## How to Contribute

### Reporting Bugs

1. Check existing issues to see if the bug has already been reported
2. Open a new issue with:
   - Clear description of the bug
   - Steps to reproduce
   - Expected vs. actual behavior
   - ESP-IDF version
   - Device type (ESP32, ESP32-S2, etc.)
   - Relevant logs/output

### Suggesting Features

1. Check existing issues to see if the feature has been suggested
2. Open a new issue with:
   - Clear description of the feature
   - Use case and motivation
   - Proposed implementation (if you have ideas)

### Pull Requests

1. Fork the repository
2. Create a feature branch:
   ```bash
   git checkout -b feature/your-feature-name
   ```
3. Make your changes:
   - Follow the coding style (see below)
   - Add tests if applicable
   - Update documentation
   - Add license headers to new files
4. Commit your changes:
   ```bash
   git commit -m "Add: Description of your changes"
   ```
   Use prefixes:
   - `Add:` for new features
   - `Fix:` for bug fixes
   - `Update:` for documentation or refactoring
   - `Remove:` for code removal
5. Push to your fork:
   ```bash
   git push origin feature/your-feature-name
   ```
6. Open a Pull Request with:
   - Clear description of changes
   - Reference to related issues
   - Testing performed

## Coding Standards

### C/C++ Style

- Follow ESP-IDF coding style guidelines
- Use 4 spaces for indentation (not tabs)
- Maximum line length: 120 characters
- Use `ESP_LOG*` macros for logging, not `printf`
- Initialize all variables
- Check return values and handle errors

### Naming Conventions

- Functions: `snake_case` for C, `camelCase` for C++
- Variables: `snake_case`
- Constants: `UPPER_SNAKE_CASE`
- Types: `snake_case_t` for typedefs

### Documentation

- Document all public APIs
- Use Doxygen-style comments for functions:
  ```c
  /**
   * Brief description
   * 
   * @param param1 Description of param1
   * @return Description of return value
   */
  ```
- Update README.md if adding new features
- Add examples for new APIs

### License Headers

All source files must include the MIT License header:

```c
/*
 * Component/File Description
 * 
 * Copyright (c) 2025 Adam G. Sweeney <agsweeney@gmail.com>
 * 
 * Permission is hereby granted...
 */
```

## Testing

- Test on actual ESP32 hardware when possible
- Test with ESP-IDF v5.0 and later versions
- Verify error handling paths
- Test edge cases and boundary conditions

## Component Development

When adding new components:

1. Create directory in `components/`
2. Add `CMakeLists.txt` with proper dependencies
3. Include license header in all files
4. Update main `CMakeLists.txt` if needed
5. Document in README.md

## Questions?

Feel free to open an issue with questions about contributing. We're happy to help!

---

Thank you for contributing to ESP32 MSSQL Client!

