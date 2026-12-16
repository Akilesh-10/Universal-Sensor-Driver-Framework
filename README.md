# USDF — Universal Sensor Driver Framework

**A modular sensor-management framework for STM32F407 firmware, bringing device-specific drivers behind a common interface and adding coordinated acquisition, monitoring, diagnostics, and a serial user interface.**

USDF is an embedded systems project exploring a reusable way to integrate and manage multiple sensors. Rather than allowing each sensor implementation to remain isolated in application code, the project provides shared sensor types, a generic device abstraction, registration/framework APIs, application services, and a UART command interface.

The repository includes STM32 firmware source, sensor drivers, MCU peripheral support, test/demo source files, and an optional Python desktop dashboard that communicates with the firmware over its existing UART CLI.

> This README describes the source and configuration present in the supplied archive. It does not imply that every feature has been production-validated or that a clean build succeeds without external dependencies.

## At a glance

- **Target:** STM32F407VGx / ARM Cortex-M4F
- **Language:** C (C11 flags in Makefile)
- **RTOS:** FreeRTOS integration/configuration present
- **Buses:** I²C and SPI modules; I²C1 used in documented sensor wiring
- **Drivers:** BMP280, INA219, MPU6050
- **Host interface:** UART CLI and optional Python serial dashboard
- **Build:** GNU Arm Embedded Toolchain + Make + OpenOCD

## Why USDF?

Sensor integration commonly involves device-specific registers, initialization sequences, data formats, and communication details. If application logic is tightly coupled to every sensor, adding or replacing devices can spread hardware-specific code across the firmware.

USDF addresses this architectural problem by separating sensor drivers from common management and application services. Drivers retain their device-specific behavior, while shared abstractions provide a consistent representation and management path for registration, initialization, reads, status, and diagnostics.

## Project objectives

1. **Reusable sensor abstraction** — common data/configuration/capability types and generic device operations.
2. **Modular drivers** — isolate each sensor's register-level and measurement-specific implementation.
3. **Central registration and management** — maintain sensor entries and provide framework-level access.
4. **Coordinated acquisition** — organize sensor processing around scheduler/task components.
5. **Runtime observability** — expose measurements, status, health and logger information through a CLI.
6. **PC-side visibility** — offer a lightweight dashboard using the firmware's existing serial command interface.
7. **Maintainable separation** — distinguish MCU support, bus communication, drivers, framework services, and application/UI logic.

## Main capabilities represented in the source

| Component | Role |
|---|---|
| `sensor_types` | Shared identifiers, status, measurement containers, configuration and capability types |
| `device_template` | Generic device structure, state/error fields, bus reference, driver data and operation callbacks |
| `sensor_registry` | Add/remove/lookup registered devices and expose registry statistics |
| `sensor_framework` | Framework APIs for registration, initialization, reads, state and health access |
| `sensor_init` | Probe/register supported sensor families; supports partial detection according to its documented result contract |
| `bus_interface`, `bus_i2c`, `bus_spi` | Communication abstraction and bus-specific modules |
| Sensor drivers | BMP280, INA219 and MPU6050 device-specific APIs and conversions |
| `sensor_scheduler` | Sampling periods, due times, execution and missed-execution statistics |
| `sensor_task` | FreeRTOS task interface for acquisition and immediate read requests |
| `sensor_filters` | Filter configuration/state and measurement filtering support |
| `sensor_health` | Success/failure counters, consecutive failures, timestamps and health states |
| `data_logger` | Buffered measurement/status/event entries and retrieval/status APIs |
| `app_sensors` | Application-level coordination of framework, scheduler and health services |
| `app_cli`, `command_parser` | UART command parsing and command handling |
| MCU support | GPIO, UART, I²C, SPI, clock, SysTick and startup code |
| Python dashboard | Serial frontend for selected sensor readings, health/status and CLI commands |
| `test_*.c` | Test/demo source for selected modules |

## Architecture

![Architecture_Diagram](Design_Artifacts/Architecture_Diagram.png)

This is a conceptual view of the project's responsibilities; exact call paths and boot sequencing are defined by the implementation files.

### Layer overview

- **MCU/peripheral layer:** clock, GPIO, timing, UART, I²C and SPI support.
- **Bus layer:** abstracts communication transport from sensor-management logic.
- **Driver layer:** handles device-specific registers, initialization, configuration and measurement conversion.
- **Device/framework layer:** standardizes operations and manages registered sensor instances.
- **Registry/initialization layer:** maintains entries and probes/registers known sensor families.
- **Application services:** coordinate reads, scheduling, filtering, health tracking and logging.
- **Interface layer:** firmware CLI plus optional host dashboard.

## Generic device model

The `device_template_t` structure represents a sensor/device using common fields such as identity/type, name, bus pointer, operational state, error information, configuration, capabilities, driver-specific data, and function pointers for operations including initialization, deinitialization, reading, writing, reset, self-test, capability retrieval, and configuration.

This design allows the management layer to work through a common operation contract while individual drivers keep their specific implementation details.

## Common measurement model

The shared `sensor_data_t` structure carries sensor identity/type, timestamp, a data union for supported measurement categories (temperature, pressure, humidity, voltage, current, power, axes or raw value), status, and a validity flag. The common representation supports framework/application-level handling; sensor-specific structures remain available for driver-level details.

## Sensor drivers

### BMP280 — temperature and pressure

The project includes `bmp280.c/.h`, with register definitions, chip-ID expectation, calibration/configuration structures and driver APIs. It is documented on the shared I²C1 bus. The dashboard presents BMP280 temperature and pressure.

### INA219 — electrical measurements

The project includes `ina219.c/.h` with configuration/calibration definitions and measurement fields for shunt voltage, bus voltage, current, power and timestamp. The initialization module lists INA219 among supported probe/register candidates. The archive's wiring guide does not specify its physical hookup, so consult the module datasheet and board configuration before connecting it.

### MPU6050 — 6-axis IMU

The project includes `mpu6050.c/.h`, configuration for accelerometer/gyro ranges, raw and processed measurement structures, and driver APIs. It is documented on I²C1. The dashboard displays selected accelerometer values.

## Runtime workflow

At a high level, firmware startup initializes MCU timing/peripherals and application resources, configures USART3 and I²C1, initializes the logger and sensor application/framework, and probes/registers known sensors. The application/RTOS and CLI components then provide acquisition and user-facing access according to the configured firmware.

For exact initialization order, task creation, error handling and runtime behavior, inspect `main.c` and the relevant module implementations.

## UART command interface

The command parser defines command families for sensor listing, status, health, reading, logger, help, configuration and reset. Use the firmware's help response to discover the exact accepted syntax and currently implemented command behavior; command categories in an enum alone do not guarantee every command path is fully implemented.

**Serial port settings:** 9600 baud, 8 data bits, no parity, 1 stop bit (8N1).

Only one serial application should own a COM port at a time. Close VS Code Serial Monitor before connecting the dashboard to the same adapter, and vice versa.

## Python desktop dashboard

![Dashboard_Demo](Design_Artifacts/dashboard_demo.png)

The `dashboard/` folder is an optional host-side visual frontend. It does not replace or alter the embedded framework and does not introduce a separate telemetry protocol: it sends textual CLI commands over serial and interprets firmware responses.

Documented dashboard functions include:
- COM-port and baud selection / connection status
- quick CLI actions such as `help`, `sensors`, `status`, `health`, and logger status
- selected BMP280 temperature/pressure and MPU6050 accelerometer readouts
- sensor/health information, console and custom command entry

### Install and run

```sh
python -m pip install -r dashboard/requirements.txt
python dashboard/usdf_dashboard.py
```

## Hardware and wiring

### Target configuration

- STM32F407VGx, Cortex-M4F
- I²C1 SCL: PB6
- I²C1 SDA: PB7
- USART3 documented pins: PB10 TX, PB11 RX
- UART: 9600, 8N1
- Programming/debug: ST-Link with OpenOCD

### BMP280 and MPU6050 — shared I²C1

| Sensor pin | STM32 connection |
|---|---|
| VCC | 3.3-V-compatible supply |
| GND | GND |
| SCL | PB6 / I²C1 SCL |
| SDA | PB7 / I²C1 SDA |

Both sensors share the bus; ensure distinct addresses and electrically compatible modules/pull-ups. Confirm breakout-board voltage requirements before powering.

### CP2102 USB-to-UART

The project's wiring notes associate the adapter with PB10/PB11 and GND. UART signals should be crossed (adapter TX → MCU RX; adapter RX → MCU TX), so verify the actual USART3 alternate-function mapping and board schematic against `usd/uart.c` and the firmware configuration before connecting. Do not infer signal direction from adapter labels alone.

## Build dependencies

Install/configure:

- GNU Arm Embedded Toolchain (`arm-none-eabi-gcc`, `objcopy`, `size`)
- GNU Make
- OpenOCD with ST-Link support
- CMSIS Core and STM32F4 device headers/source
- FreeRTOS-Kernel, GCC ARM_CM4F port and heap implementation
- Python 3.10+ and `pyserial` for dashboard

The Makefile expects external dependency folders at repository root:

```text
CMSIS/
FreeRTOS-Kernel/
```

Expected CMSIS locations include `Include`, `Device/ST/STM32F4xx/Include`, and `Device/ST/STM32F4xx/Source/Templates`. FreeRTOS locations include `include`, `portable/GCC/ARM_CM4F`, and `portable/MemMang` (the Makefile selects `heap_4.c`). Change `CMSIS_DIR` and `FREERTOS_DIR` in the Makefile if your paths differ. Ensure the FreeRTOS configuration and port are compatible with the target and `usd/FreeRTOSConfig.h`.

## Build

From the repository root, after supplying dependencies:

```sh
make
```

The default Makefile target produces ELF, HEX and BIN outputs and reports size. Generated files are placed under `build/`.

```sh
make clean
```

Note: the current clean recipe uses Windows-style `rmdir` syntax and may require adaptation in Linux/macOS shells.

## Flash

Connect ST-Link and ensure OpenOCD is installed/configured:

```sh
make flash
```

The current recipe invokes OpenOCD with ST-Link and STM32F4 target configuration, programs the ELF, verifies, and resets the MCU.

## Tests and validation

The archive contains test/demo source files for BMP280, INA219, MPU6050, filters and ring buffer. The supplied Makefile explicitly excludes `usd/test_*.c` from the firmware build and does not define a dedicated test target. Therefore these files are not automatically executed by `make`.

A strong release validation checklist is:
- perform a clean build after installing dependencies;
- run module tests using an explicitly configured test harness;
- verify sensor detection and bus addresses on hardware;
- validate UART CLI responses and dashboard parsing;
- document tested board, sensor modules and firmware revision.

## Repository layout

```text
.
├── main.c
├── startup.c
├── linker_script.ld
├── Makefile
├── usd/
│   ├── sensor_types.h
│   ├── device_template.c/.h
│   ├── sensor_framework.c/.h
│   ├── sensor_registry.c/.h
│   ├── sensor_init.c/.h
│   ├── sensor_scheduler.c/.h
│   ├── sensor_task.c/.h
│   ├── sensor_filters.c/.h
│   ├── sensor_health.c/.h
│   ├── data_logger.c/.h
│   ├── app_sensors.c/.h
│   ├── app_cli.c/.h
│   ├── command_parser.c/.h
│   ├── bus_interface.c/.h
│   ├── bus_i2c.c/.h
│   ├── bus_spi.c/.h
│   ├── bmp280.c/.h
│   ├── ina219.c/.h
│   ├── mpu6050.c/.h
│   ├── i2c.c/.h, spi.c/.h, uart.c/.h, gpio.c/.h
│   ├── ring_buffer.c/.h, json_encoder.c/.h
│   ├── system_clock.c/.h, systick.c/.h
│   ├── freertos_hooks.c/.h
│   └── test_*.c
├── dashboard/
│   ├── usdf_dashboard.py
│   ├── requirements.txt
└── build/                 
```
