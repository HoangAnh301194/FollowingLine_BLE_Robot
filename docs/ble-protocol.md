# BLE Protocol

## Service

- Service UUID: `0000ffe0-0000-1000-8000-00805f9b34fb`
- Characteristic UUID: `0000ffe1-0000-1000-8000-00805f9b34fb`

The firmware expects JSON messages written to the characteristic and sends JSON notifications back on the same characteristic.

## Commands

### `GET_STATUS`

```json
{ "cmd": "GET_STATUS" }
```

### `SET_PID`

```json
{ "cmd": "SET_PID", "kp": 1.2, "ki": 0.02, "kd": 4.0 }
```

### `SET_SPEEDS`

```json
{ "cmd": "SET_SPEEDS", "base": 85, "max": 180, "turn": 220, "boost": 130 }
```

### `SET_ADVANCED`

```json
{
  "cmd": "SET_ADVANCED",
  "straightThreshold": 60,
  "boostEnableCount": 3,
  "speedStep": 15,
  "speedChangeDelay": 2,
  "thresholdOffset": 200
}
```

### `START_CALIBRATION`

```json
{ "cmd": "START_CALIBRATION", "type": "white" }
```

or

```json
{ "cmd": "START_CALIBRATION", "type": "black" }
```

### `START_ROBOT`

```json
{ "cmd": "START_ROBOT" }
```

### `STOP_ROBOT`

```json
{ "cmd": "STOP_ROBOT" }
```

### `RESET_ROBOT`

```json
{ "cmd": "RESET_ROBOT" }
```

### `MANUAL_CONTROL`

```json
{ "cmd": "MANUAL_CONTROL", "left": 120, "right": 120 }
```

### `GET_SENSORS`

```json
{ "cmd": "GET_SENSORS" }
```

## Notification Types

### `response`

```json
{
  "type": "response",
  "status": "SUCCESS",
  "message": "Robot started",
  "timestamp": 12345
}
```

### `status`

Includes mode, running state, calibration state, tuning values, and current line status when calibrated.

### `sensors`

Includes:

- `raw`
- `digital`
- `white`
- `black`
- `thresholds`
- `linePosition`
- `lineDetected`

### `calibration_progress`

```json
{ "type": "calibration_progress", "stage": "white", "progress": 40 }
```
