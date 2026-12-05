# STM32F401CCU6 Meteostation

Firmware for a weather-station project targeting the STM32F401CCU6. The project
aims to provide maintainable, portable firmware and supporting hardware
documentation.

## Current state

The firmware currently provides its startup, diagnostics, and UART logging
foundation:

- Asynchronous UART transmission using ring-buffer.
- Log messages with severity levels and a consistent `[LEVEL] message` format.
- Startup retry and degraded-startup handling.
- Debugger-visible error and assertion diagnostics, with an STM32-specific
  diagnostics port.
- Host-side unit tests for application initialization, startup, diagnostics,
  logging, and UART transmission.

## Requirements

- CMake 3.22 or newer
- Ninja
- GNU Arm Embedded Toolchain (`arm-none-eabi-gcc`)
- A host C compiler for host tests (for example, GCC)
- `clang-format` and `clang-tidy` for formatting and static analysis (optional)

## Build firmware

From project's root directory, run commands

For Debug Preset:

```sh
cmake -S . -B build/Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -G Ninja -DCMAKE_TOOLCHAIN_FILE=vendor/CubeMX_Meteostation/cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Debug

cmake --build build/Debug
```

For Release Preset:

```sh
cmake -S . -B build/Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -G Ninja -DCMAKE_TOOLCHAIN_FILE=vendor/CubeMX_Meteostation/cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Release

cmake --build build/Release
```

## Test and check

### Host unit tests

The host test build uses the system C compiler and mocked STM32 HAL calls; it
does not require the ARM toolchain or connected hardware. Run:

```sh
cmake -S . -B build/host-tests -G Ninja -DMETEOSTATION_HOST_TESTS_ONLY=ON
cmake --build build/host-tests
ctest --test-dir build/host-tests --output-on-failure
```

### Formatting and static analysis

Project uses clang-format and clang-tidy, so if needed, you can use next commands 
if you want to follow project's guidelines:

```sh
find app drivers toolchain platform -type f \( -name '*.c' -o -name '*.h' \) -exec clang-format -i {} +
find app drivers toolchain platform -type f -name '*.c' -exec clang-tidy -p build/Debug {} +
```
Configure the Debug or Release builds first for clang-tidy

## Language, style, and tool versions

- Language: ISO C11 (`CMAKE_C_STANDARD 11`), with GNU C extensions enabled by
  CMake (`CMAKE_C_EXTENSIONS ON`, i.e. GNU C11).
- Style: custom GNU-based

| Tool | Version |
| --- | --- |
| C | C11 with GNU extensions |
| CMake | 4.4.4 |
| Ninja | 1.13.2 |
| GNU Arm Embedded Toolchain | 16.2.0 |
| Host C compiler | gcc 16.2.1 |
| clang-format | 23.1.4 |
| clang-tidy | 23.1.4 |

## Hardware and future features

The project is being developed for an STM32F401CCU6-based weather station.
Planned or intended hardware includes:

- AHT10 temperature and humidity sensor
- BMP280 pressure and temperature sensor
- Digital light sensor module
- OLED display (SSD1315)
- USB-to-UART converter
- Status LEDs

## License

This project is distributed under the MIT License. See [LICENSE](LICENSE).
