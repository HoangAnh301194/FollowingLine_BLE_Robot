# BLE Follow Line Robot

This repository is now organized around the three main parts of the project:

- `firmware/`: ESP32 firmware source, headers, and partition table
- `web/`: browser-based Web Bluetooth controller
- `hardware/`: Schematic files
- `docs/`: setup notes, BLE protocol reference, and pin mapping

![Robot](robot.JPG)

## Quick Start

Build the firmware from the repository root:

```powershell
pio run
```

Upload and monitor:

```powershell
pio run -t upload
pio device monitor
```

Serve the web controller from the `web/` directory with a local static server so Web Bluetooth runs in a secure context. The setup notes in `docs/setup.md` include a simple example.

## Firmware Architecture

The firmware has been split so `firmware/src/main.cpp` only delegates to the application entrypoints:

- `app_core`: startup and main loop orchestration
- `app_state`: shared runtime state and defaults
- `hardware_io`: GPIO and MUX initialization
- `motor_control`: BTS7960 PWM drive helpers
- `buzzer`: non-blocking buzzer timing
- `sensor_array`: sensor reads, calibration, and thresholding
- `line_control`: PID loop and speed smoothing
- `ble_link`: BLE server, JSON commands, and status messages
- `buttons`: physical button interrupts and manual flow
- `status_led`: mode-dependent LED behavior

## Web Controller

The Web Bluetooth UI has been split into:

- `web/index.html`
- `web/styles.css`
- `web/app.js`

This keeps layout, styling, and client logic separate and easier to maintain.
