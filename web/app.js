const SERVICE_UUID = "0000ffe0-0000-1000-8000-00805f9b34fb";
const CHARACTERISTIC_UUID = "0000ffe1-0000-1000-8000-00805f9b34fb";
const SENSOR_COUNT = 16;

const state = {
  bluetoothDevice: null,
  bluetoothServer: null,
  bluetoothService: null,
  bluetoothCharacteristic: null,
  isConnected: false,
  pidInitialized: false,
  speedsInitialized: false,
  advancedInitialized: false,
  autoRefreshId: null,
};

const ui = {};

document.addEventListener("DOMContentLoaded", () => {
  cacheDom();
  bindEvents();
  initSensorDisplay();
  initJoystick();
  updateConnectionStatus();

  if (!("bluetooth" in navigator)) {
    ui.connectBtn.disabled = true;
    addLog("Web Bluetooth is not available in this browser.");
  }
});

function cacheDom() {
  ui.connectionStatus = document.getElementById("connectionStatus");
  ui.robotStatus = document.getElementById("robotStatus");
  ui.robotMode = document.getElementById("robotMode");
  ui.linePosition = document.getElementById("linePosition");
  ui.connectBtn = document.getElementById("connectBtn");
  ui.disconnectBtn = document.getElementById("disconnectBtn");
  ui.getStatusBtn = document.getElementById("getStatusBtn");
  ui.startRobotBtn = document.getElementById("startRobotBtn");
  ui.stopRobotBtn = document.getElementById("stopRobotBtn");
  ui.resetRobotBtn = document.getElementById("resetRobotBtn");
  ui.calibrateWhiteBtn = document.getElementById("calibrateWhiteBtn");
  ui.calibrateBlackBtn = document.getElementById("calibrateBlackBtn");
  ui.updatePidBtn = document.getElementById("updatePidBtn");
  ui.updateSpeedsBtn = document.getElementById("updateSpeedsBtn");
  ui.updateAdvancedBtn = document.getElementById("updateAdvancedBtn");
  ui.getSensorsBtn = document.getElementById("getSensorsBtn");
  ui.clearLogBtn = document.getElementById("clearLogBtn");
  ui.stopMotorsBtn = document.getElementById("stopMotorsBtn");
  ui.leftMotor = document.getElementById("leftMotor");
  ui.rightMotor = document.getElementById("rightMotor");
  ui.leftValue = document.getElementById("leftValue");
  ui.rightValue = document.getElementById("rightValue");
  ui.pidKp = document.getElementById("pidKp");
  ui.pidKi = document.getElementById("pidKi");
  ui.pidKd = document.getElementById("pidKd");
  ui.speedBase = document.getElementById("speedBase");
  ui.speedMax = document.getElementById("speedMax");
  ui.speedTurn = document.getElementById("speedTurn");
  ui.speedBoost = document.getElementById("speedBoost");
  ui.straightThreshold = document.getElementById("straightThreshold");
  ui.boostEnableCount = document.getElementById("boostEnableCount");
  ui.speedStep = document.getElementById("speedStep");
  ui.thresholdOffset = document.getElementById("thresholdOffset");
  ui.digitalSensors = document.getElementById("digitalSensors");
  ui.rawSensors = document.getElementById("rawSensors");
  ui.logDisplay = document.getElementById("logDisplay");
}

function bindEvents() {
  ui.connectBtn.addEventListener("click", connectToRobot);
  ui.disconnectBtn.addEventListener("click", disconnectFromRobot);
  ui.getStatusBtn.addEventListener("click", getStatus);
  ui.startRobotBtn.addEventListener("click", startRobot);
  ui.stopRobotBtn.addEventListener("click", stopRobot);
  ui.resetRobotBtn.addEventListener("click", resetRobot);
  ui.calibrateWhiteBtn.addEventListener("click", () => startCalibration("white"));
  ui.calibrateBlackBtn.addEventListener("click", () => startCalibration("black"));
  ui.updatePidBtn.addEventListener("click", updatePid);
  ui.updateSpeedsBtn.addEventListener("click", updateSpeeds);
  ui.updateAdvancedBtn.addEventListener("click", updateAdvanced);
  ui.getSensorsBtn.addEventListener("click", getSensors);
  ui.clearLogBtn.addEventListener("click", clearLog);
  ui.stopMotorsBtn.addEventListener("click", stopMotors);
  ui.leftMotor.addEventListener("input", updateManualControl);
  ui.rightMotor.addEventListener("input", updateManualControl);
  window.addEventListener("beforeunload", handleBeforeUnload);
}

function initSensorDisplay() {
  for (let index = 0; index < SENSOR_COUNT; index += 1) {
    const digitalCell = document.createElement("div");
    digitalCell.className = "sensor-cell";
    digitalCell.id = `digital-${index}`;
    digitalCell.textContent = "0";
    ui.digitalSensors.appendChild(digitalCell);

    const rawCell = document.createElement("div");
    rawCell.className = "sensor-cell";
    rawCell.id = `raw-${index}`;
    rawCell.textContent = "0";
    ui.rawSensors.appendChild(rawCell);
  }
}

function initJoystick() {
  const joystick = document.getElementById("joystick");
  const handle = document.getElementById("joystickHandle");
  let isDragging = false;

  const updateJoystickPosition = (x, y) => {
    const rect = joystick.getBoundingClientRect();
    const centerX = rect.width / 2;
    const centerY = rect.height / 2;
    const radius = centerX - 20;

    let deltaX = x - centerX;
    let deltaY = y - centerY;
    const distance = Math.sqrt((deltaX * deltaX) + (deltaY * deltaY));

    if (distance > radius) {
      deltaX = (deltaX / distance) * radius;
      deltaY = (deltaY / distance) * radius;
    }

    handle.style.left = `${centerX + deltaX}px`;
    handle.style.top = `${centerY + deltaY}px`;

    const leftSpeed = Math.round(-deltaY - deltaX);
    const rightSpeed = Math.round(-deltaY + deltaX);
    const constrainedLeft = Math.max(-255, Math.min(255, leftSpeed * 2));
    const constrainedRight = Math.max(-255, Math.min(255, rightSpeed * 2));

    ui.leftMotor.value = constrainedLeft;
    ui.rightMotor.value = constrainedRight;
    ui.leftValue.textContent = String(constrainedLeft);
    ui.rightValue.textContent = String(constrainedRight);

    if (state.isConnected) {
      sendManualControl(constrainedLeft, constrainedRight);
    }
  };

  const resetJoystick = () => {
    handle.style.left = "50%";
    handle.style.top = "50%";
  };

  handle.addEventListener("mousedown", (event) => {
    isDragging = true;
    event.preventDefault();
  });

  handle.addEventListener("touchstart", (event) => {
    isDragging = true;
    event.preventDefault();
  });

  document.addEventListener("mousemove", (event) => {
    if (!isDragging) {
      return;
    }

    const rect = joystick.getBoundingClientRect();
    updateJoystickPosition(event.clientX - rect.left, event.clientY - rect.top);
  });

  document.addEventListener(
    "touchmove",
    (event) => {
      if (!isDragging) {
        return;
      }

      const rect = joystick.getBoundingClientRect();
      const touch = event.touches[0];
      updateJoystickPosition(touch.clientX - rect.left, touch.clientY - rect.top);
      event.preventDefault();
    },
    { passive: false }
  );

  const releaseJoystick = () => {
    if (!isDragging) {
      return;
    }

    isDragging = false;
    resetJoystick();
    ui.leftMotor.value = 0;
    ui.rightMotor.value = 0;
    ui.leftValue.textContent = "0";
    ui.rightValue.textContent = "0";

    if (state.isConnected) {
      sendManualControl(0, 0);
    }
  };

  document.addEventListener("mouseup", releaseJoystick);
  document.addEventListener("touchend", releaseJoystick);
}

function addLog(message) {
  const timestamp = new Date().toLocaleTimeString();
  ui.logDisplay.textContent += `[${timestamp}] ${message}\n`;
  ui.logDisplay.scrollTop = ui.logDisplay.scrollHeight;
}

function clearLog() {
  ui.logDisplay.textContent = "";
}

async function connectToRobot() {
  if (!("bluetooth" in navigator)) {
    addLog("Web Bluetooth is not supported in this browser.");
    return;
  }

  try {
    addLog("Searching for robot...");

    state.bluetoothDevice = await navigator.bluetooth.requestDevice({
      filters: [{ name: "LineFollowing_Robot" }],
      optionalServices: [SERVICE_UUID],
    });

    state.bluetoothDevice.addEventListener("gattserverdisconnected", handleUnexpectedDisconnect);

    addLog("Connecting to robot...");
    state.bluetoothServer = await state.bluetoothDevice.gatt.connect();
    state.bluetoothService = await state.bluetoothServer.getPrimaryService(SERVICE_UUID);
    state.bluetoothCharacteristic = await state.bluetoothService.getCharacteristic(
      CHARACTERISTIC_UUID
    );

    await state.bluetoothCharacteristic.startNotifications();
    state.bluetoothCharacteristic.addEventListener(
      "characteristicvaluechanged",
      handleNotification
    );

    state.pidInitialized = false;
    state.speedsInitialized = false;
    state.advancedInitialized = false;

    setConnected(true);
    addLog("Connected successfully.");
    setTimeout(getStatus, 750);
  } catch (error) {
    addLog(`Connection failed: ${error.message}`);
    console.error("Connection error:", error);
  }
}

async function disconnectFromRobot() {
  try {
    if (state.bluetoothDevice?.gatt?.connected) {
      state.bluetoothDevice.gatt.disconnect();
    }
  } catch (error) {
    addLog(`Disconnect error: ${error.message}`);
    console.error("Disconnect error:", error);
  } finally {
    setConnected(false);
    addLog("Disconnected from robot.");
  }
}

function handleUnexpectedDisconnect() {
  setConnected(false);
  addLog("Robot disconnected.");
}

function handleBeforeUnload() {
  if (state.isConnected) {
    disconnectFromRobot();
  }
}

function setConnected(isConnected) {
  state.isConnected = isConnected;

  if (isConnected) {
    startAutoRefresh();
  } else {
    stopAutoRefresh();
  }

  updateConnectionStatus();
}

function updateConnectionStatus() {
  ui.connectionStatus.textContent = state.isConnected ? "Connected" : "Disconnected";
  ui.connectionStatus.className = `status-value ${state.isConnected ? "connected" : "disconnected"}`;
  ui.connectBtn.disabled = state.isConnected;
  ui.disconnectBtn.disabled = !state.isConnected;
}

function startAutoRefresh() {
  stopAutoRefresh();
  state.autoRefreshId = window.setInterval(() => {
    if (state.isConnected) {
      getSensors();
    }
  }, 3000);
}

function stopAutoRefresh() {
  if (state.autoRefreshId !== null) {
    window.clearInterval(state.autoRefreshId);
    state.autoRefreshId = null;
  }
}

function handleNotification(event) {
  const value = new TextDecoder().decode(event.target.value);

  try {
    const data = JSON.parse(value);
    addLog(`${data.type}: ${JSON.stringify(data)}`);

    if (data.type === "status") {
      updateRobotStatus(data);
      return;
    }

    if (data.type === "sensors") {
      updateSensorDisplay(data);
      return;
    }

    if (data.type === "response") {
      addLog(`${data.status}: ${data.message}`);
      return;
    }

    if (data.type === "calibration_progress") {
      addLog(`${data.stage} calibration: ${data.progress}%`);
    }
  } catch (error) {
    addLog(`Raw: ${value}`);
  }
}

function updateRobotStatus(data) {
  ui.robotStatus.textContent = data.status || "Unknown";
  ui.robotMode.textContent = getModeText(data.mode);

  if (data.linePosition !== undefined) {
    ui.linePosition.textContent = String(data.linePosition);
  }

  if (data.pid && !state.pidInitialized) {
    ui.pidKp.value = data.pid.kp;
    ui.pidKi.value = data.pid.ki;
    ui.pidKd.value = data.pid.kd;
    state.pidInitialized = true;
  }

  if (data.speeds && !state.speedsInitialized) {
    ui.speedBase.value = data.speeds.base;
    ui.speedMax.value = data.speeds.max;
    ui.speedTurn.value = data.speeds.turn;
    ui.speedBoost.value = data.speeds.boost;
    state.speedsInitialized = true;
  }

  if (data.advanced && !state.advancedInitialized) {
    ui.straightThreshold.value = data.advanced.straightThreshold;
    ui.boostEnableCount.value = data.advanced.boostEnableCount;
    ui.speedStep.value = data.advanced.speedStep;
    ui.thresholdOffset.value = data.advanced.thresholdOffset;
    state.advancedInitialized = true;
  }
}

function updateSensorDisplay(data) {
  if (Array.isArray(data.digital)) {
    for (let index = 0; index < SENSOR_COUNT; index += 1) {
      const cell = document.getElementById(`digital-${index}`);
      const isActive = Boolean(data.digital[index]);
      cell.textContent = isActive ? "1" : "0";
      cell.className = `sensor-cell${isActive ? " active" : ""}`;
    }
  }

  if (Array.isArray(data.raw)) {
    for (let index = 0; index < SENSOR_COUNT; index += 1) {
      const cell = document.getElementById(`raw-${index}`);
      cell.textContent = String(data.raw[index] ?? 0);
    }
  }

  if (data.linePosition !== undefined) {
    ui.linePosition.textContent = String(data.linePosition);
  }
}

function getModeText(mode) {
  const modes = {
    0: "Idle",
    1: "BLE",
    2: "Manual Cal White",
    3: "Manual Cal Black",
    4: "Manual Running",
  };

  return modes[mode] || "Unknown";
}

async function sendCommand(command) {
  if (!state.isConnected || !state.bluetoothCharacteristic) {
    addLog("Not connected to robot.");
    return;
  }

  try {
    const payload = JSON.stringify(command);
    addLog(`Sending: ${payload}`);
    const encoder = new TextEncoder();
    await state.bluetoothCharacteristic.writeValue(encoder.encode(payload));
  } catch (error) {
    addLog(`Send error: ${error.message}`);
    console.error("Send error:", error);
  }
}

function getStatus() {
  sendCommand({ cmd: "GET_STATUS" });
}

function updatePid() {
  sendCommand({
    cmd: "SET_PID",
    kp: parseFloat(ui.pidKp.value),
    ki: parseFloat(ui.pidKi.value),
    kd: parseFloat(ui.pidKd.value),
  });
}

function updateSpeeds() {
  sendCommand({
    cmd: "SET_SPEEDS",
    base: parseInt(ui.speedBase.value, 10),
    max: parseInt(ui.speedMax.value, 10),
    turn: parseInt(ui.speedTurn.value, 10),
    boost: parseInt(ui.speedBoost.value, 10),
  });
}

function updateAdvanced() {
  sendCommand({
    cmd: "SET_ADVANCED",
    straightThreshold: parseInt(ui.straightThreshold.value, 10),
    boostEnableCount: parseInt(ui.boostEnableCount.value, 10),
    speedStep: parseInt(ui.speedStep.value, 10),
    speedChangeDelay: 2,
    thresholdOffset: parseInt(ui.thresholdOffset.value, 10),
  });
}

function startCalibration(type) {
  sendCommand({
    cmd: "START_CALIBRATION",
    type,
  });
}

function startRobot() {
  sendCommand({ cmd: "START_ROBOT" });
}

function stopRobot() {
  sendCommand({ cmd: "STOP_ROBOT" });
}

function resetRobot() {
  sendCommand({ cmd: "RESET_ROBOT" });
}

function getSensors() {
  sendCommand({ cmd: "GET_SENSORS" });
}

function updateManualControl() {
  const left = parseInt(ui.leftMotor.value, 10);
  const right = parseInt(ui.rightMotor.value, 10);

  ui.leftValue.textContent = String(left);
  ui.rightValue.textContent = String(right);

  if (state.isConnected) {
    sendManualControl(left, right);
  }
}

function sendManualControl(left, right) {
  sendCommand({
    cmd: "MANUAL_CONTROL",
    left,
    right,
  });
}

function stopMotors() {
  ui.leftMotor.value = 0;
  ui.rightMotor.value = 0;
  ui.leftValue.textContent = "0";
  ui.rightValue.textContent = "0";

  const handle = document.getElementById("joystickHandle");
  handle.style.left = "50%";
  handle.style.top = "50%";

  sendManualControl(0, 0);
}
