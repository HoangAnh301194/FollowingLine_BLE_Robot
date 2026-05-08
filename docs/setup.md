# Setup

## Firmware

Requirements:

- PlatformIO Core or VS Code with the PlatformIO extension
- ESP32 development board connected over USB

Common commands from the repository root:

```powershell
pio run
pio run -t upload
pio device monitor
```

The root `platformio.ini` points PlatformIO to `firmware/src` and `firmware/include`, so you can build from the repository root without changing directories.

## Web BLE Controller

Web Bluetooth usually works best from a secure context such as `http://localhost`.

One lightweight option:

```powershell
python -m http.server 8080 -d web
```

Then open:

```text
http://localhost:8080
```

Use a Chromium-based browser such as Chrome or Edge if you need reliable Web Bluetooth support.

## Suggested Workflow

1. Build the firmware with `pio run`.
2. Flash the ESP32 with `pio run -t upload`.
3. Start the local server for `web/`.
4. Open the web controller and connect to `LineFollowing_Robot`.
5. Run white calibration, then black calibration, then start the robot.
