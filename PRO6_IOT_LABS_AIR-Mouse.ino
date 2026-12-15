/*
  PRO6-IOT-LABS
  PRO6-IOT-SIGNATURE

  ESP32-C3 Super Mini + MPU6050 BLE Air Mouse
 
  BLE identity is fixed in this source:
    Device name: PRO6-IOT-LABS
    Manufacturer: PRO6-IOT-SIGNATURE

  NOTE:
  This .ino is source code 
*/


#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <HijelHID_BLEMouse.h>

// =====================================================
// PRO6-IOT-LABS BLE AIR MOUSE
// ESP32-C3 SUPER MINI + MPU6050
// OLED REMOVED
// =====================================================

// ---------------- PIN CONFIGURATION ----------------
#define SDA_PIN       4
#define SCL_PIN       5
#define BOOT_PIN      9

// ---------------- MPU6050 ----------------
#define MPU_ADDR_1    0x68
#define MPU_ADDR_2    0x69

#define REG_PWR_MGMT_1  0x6B
#define REG_CONFIG      0x1A
#define REG_GYRO_CONFIG 0x1B
#define REG_GYRO_XOUT_H 0x43

uint8_t mpuAddress = MPU_ADDR_1;

// ---------------- MOUSE SETTINGS ----------------
#define SAMPLE_INTERVAL_MS  10

#define MOUSE_SENSITIVITY   24.0f
#define MIN_GYRO_DEADZONE   1.5f
#define FILTER_ALPHA        0.30f
#define BIAS_TRACK_RATE     0.0008f

// ---------------- BUTTON SETTINGS ----------------
#define DEBOUNCE_MS         35
#define HOLD_TIME_MS        180
#define DOUBLE_CLICK_MS     350

// ---------------- BLE MOUSE ----------------
HijelBLEMouse mouse("PRO6-IOT-LABS", "PRO6-IOT-SIGNATURE");

// ---------------- GYRO VARIABLES ----------------
float gyroBiasX = 0;
float gyroBiasY = 0;
float gyroBiasZ = 0;

float gyroLimitX = MIN_GYRO_DEADZONE;
float gyroLimitZ = MIN_GYRO_DEADZONE;

float filteredGX = 0;
float filteredGZ = 0;

float remainderX = 0;
float remainderY = 0;

// ---------------- TIMING ----------------
unsigned long lastSampleTime = 0;
unsigned long lastButtonChange = 0;

// ---------------- BUTTON STATE ----------------
bool lastButtonReading = HIGH;
bool buttonState = HIGH;

bool holdActive = false;
bool pendingClick = false;

unsigned long buttonPressTime = 0;
unsigned long pendingClickTime = 0;

// =====================================================
// I2C FUNCTIONS
// =====================================================

bool writeMPURegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(mpuAddress);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool readMPURegisters(uint8_t reg, uint8_t *buffer, uint8_t length) {
  Wire.beginTransmission(mpuAddress);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  uint8_t received = Wire.requestFrom(mpuAddress, length);

  if (received != length) {
    return false;
  }

  for (uint8_t i = 0; i < length; i++) {
    buffer[i] = Wire.read();
  }

  return true;
}

// =====================================================
// DETECT MPU6050
// =====================================================

bool detectMPU() {
  const uint8_t addresses[] = {MPU_ADDR_1, MPU_ADDR_2};

  for (uint8_t i = 0; i < 2; i++) {
    mpuAddress = addresses[i];

    Wire.beginTransmission(mpuAddress);

    if (Wire.endTransmission() == 0) {
      Serial.print("MPU6050 FOUND AT 0x");
      Serial.println(mpuAddress, HEX);
      return true;
    }
  }

  return false;
}

// =====================================================
// INITIALIZE MPU6050
// =====================================================

bool initializeMPU() {
  if (!writeMPURegister(REG_PWR_MGMT_1, 0x00)) {
    return false;
  }

  delay(100);

  if (!writeMPURegister(REG_CONFIG, 0x03)) {
    return false;
  }

  if (!writeMPURegister(REG_GYRO_CONFIG, 0x00)) {
    return false;
  }

  delay(50);

  return true;
}

// =====================================================
// READ GYROSCOPE
// =====================================================

bool readGyro(float &gx, float &gy, float &gz) {
  uint8_t data[6];

  if (!readMPURegisters(REG_GYRO_XOUT_H, data, 6)) {
    return false;
  }

  int16_t rawGX = (int16_t)((data[0] << 8) | data[1]);
  int16_t rawGY = (int16_t)((data[2] << 8) | data[3]);
  int16_t rawGZ = (int16_t)((data[4] << 8) | data[5]);

  gx = rawGX / 131.0f;
  gy = rawGY / 131.0f;
  gz = rawGZ / 131.0f;

  return true;
}

// =====================================================
// CALIBRATION WITH NOISE MEASUREMENT
// KEEP THE MOUSE COMPLETELY STILL
// =====================================================

void calibrateGyro() {
  Serial.println();
  Serial.println("================================");
  Serial.println("GYROSCOPE CALIBRATION");
  Serial.println("KEEP DEVICE COMPLETELY STILL");
  Serial.println("================================");

  const int samples = 400;

  double sumX = 0;
  double sumY = 0;
  double sumZ = 0;

  double sumSqX = 0;
  double sumSqZ = 0;

  int validSamples = 0;

  for (int i = 0; i < samples; i++) {
    float gx, gy, gz;

    if (readGyro(gx, gy, gz)) {
      sumX += gx;
      sumY += gy;
      sumZ += gz;

      sumSqX += gx * gx;
      sumSqZ += gz * gz;

      validSamples++;
    }

    delay(5);
  }

  if (validSamples < 100) {
    Serial.println("CALIBRATION FAILED: MPU READ ERROR");
    return;
  }

  gyroBiasX = sumX / validSamples;
  gyroBiasY = sumY / validSamples;
  gyroBiasZ = sumZ / validSamples;

  float varianceX =
    (sumSqX / validSamples) - (gyroBiasX * gyroBiasX);

  float varianceZ =
    (sumSqZ / validSamples) - (gyroBiasZ * gyroBiasZ);

  if (varianceX < 0) varianceX = 0;
  if (varianceZ < 0) varianceZ = 0;

  float noiseX = sqrtf(varianceX);
  float noiseZ = sqrtf(varianceZ);

  gyroLimitX = noiseX * 3.5f + 0.3f;
  gyroLimitZ = noiseZ * 3.5f + 0.3f;

  if (gyroLimitX < MIN_GYRO_DEADZONE)
    gyroLimitX = MIN_GYRO_DEADZONE;

  if (gyroLimitZ < MIN_GYRO_DEADZONE)
    gyroLimitZ = MIN_GYRO_DEADZONE;

  if (gyroLimitX > 5.0f) gyroLimitX = 5.0f;
  if (gyroLimitZ > 5.0f) gyroLimitZ = 5.0f;

  Serial.println("CALIBRATION COMPLETE");

  Serial.print("BIAS X: ");
  Serial.println(gyroBiasX, 4);

  Serial.print("BIAS Y: ");
  Serial.println(gyroBiasY, 4);

  Serial.print("BIAS Z: ");
  Serial.println(gyroBiasZ, 4);

  Serial.print("DEADZONE X: ");
  Serial.println(gyroLimitX, 3);

  Serial.print("DEADZONE Z: ");
  Serial.println(gyroLimitZ, 3);

  Serial.println("================================");
}

// =====================================================
// APPLY NOISE DEADZONE
// =====================================================

float applyDeadzone(float value, float threshold) {
  if (value > threshold) {
    return value - threshold;
  }

  if (value < -threshold) {
    return value + threshold;
  }

  return 0;
}

// =====================================================
// BOOT BUTTON PROCESSING
//
// SHORT PRESS       = LEFT CLICK
// DOUBLE SHORT      = RIGHT CLICK
// HOLD              = LEFT BUTTON DRAG
// =====================================================

void processButton() {
  bool reading = digitalRead(BOOT_PIN);
  unsigned long now = millis();

  if (reading != lastButtonReading) {
    lastButtonChange = now;
    lastButtonReading = reading;
  }

  if ((now - lastButtonChange) < DEBOUNCE_MS) {
    return;
  }

  if (reading != buttonState) {
    buttonState = reading;

    // BUTTON PRESSED
    if (buttonState == LOW) {
      buttonPressTime = now;
      holdActive = false;
    }

    // BUTTON RELEASED
    else {
      if (holdActive) {
        if (mouse.isPaired()) {
          mouse.release(MouseButton::Left);
        }

        holdActive = false;

        Serial.println("DRAG RELEASED");
      }

      else {
        unsigned long pressDuration = now - buttonPressTime;

        if (pressDuration < HOLD_TIME_MS) {
          if (pendingClick &&
              (now - pendingClickTime <= DOUBLE_CLICK_MS)) {

            pendingClick = false;

            if (mouse.isPaired()) {
              mouse.click(MouseButton::Right, 25);
            }

            Serial.println("RIGHT CLICK");
          }

          else {
            pendingClick = true;
            pendingClickTime = now;
          }
        }
      }
    }
  }

  // HOLD DETECTION
  if (buttonState == LOW &&
      !holdActive &&
      (now - buttonPressTime >= HOLD_TIME_MS)) {

    if (pendingClick) {
      if (mouse.isPaired()) {
        mouse.click(MouseButton::Left, 25);
      }

      pendingClick = false;
    }

    if (mouse.isPaired()) {
      mouse.press(MouseButton::Left);
    }

    holdActive = true;

    Serial.println("LEFT BUTTON HELD - DRAG MODE");
  }

  // SINGLE CLICK AFTER DOUBLE-CLICK WINDOW
  if (pendingClick &&
      (now - pendingClickTime > DOUBLE_CLICK_MS)) {

    pendingClick = false;

    if (mouse.isPaired()) {
      mouse.click(MouseButton::Left, 25);
    }

    Serial.println("LEFT CLICK");
  }
}

// =====================================================
// CURSOR MOVEMENT
// =====================================================

void processMouseMovement() {
  unsigned long now = millis();

  if (now - lastSampleTime < SAMPLE_INTERVAL_MS) {
    return;
  }

  float dt = (now - lastSampleTime) / 1000.0f;
  lastSampleTime = now;

  if (dt <= 0 || dt > 0.1f) {
    return;
  }

  float gx, gy, gz;

  if (!readGyro(gx, gy, gz)) {
    return;
  }

  // REMOVE CALIBRATED BIAS
  gx -= gyroBiasX;
  gy -= gyroBiasY;
  gz -= gyroBiasZ;

  // STATIONARY DETECTION
  bool stationary =
    (fabsf(gx) < gyroLimitX &&
     fabsf(gz) < gyroLimitZ);

  if (stationary) {
    // VERY SLOW BIAS TRACKING
    gyroBiasX +=
      ((gx + gyroBiasX) - gyroBiasX) * BIAS_TRACK_RATE;

    gyroBiasZ +=
      ((gz + gyroBiasZ) - gyroBiasZ) * BIAS_TRACK_RATE;

    filteredGX = 0;
    filteredGZ = 0;

    remainderX = 0;
    remainderY = 0;

    return;
  }

  // APPLY DEADZONE
  gx = applyDeadzone(gx, gyroLimitX);
  gz = applyDeadzone(gz, gyroLimitZ);

  // LOW-PASS FILTER
  filteredGX =
    FILTER_ALPHA * gx +
    (1.0f - FILTER_ALPHA) * filteredGX;

  filteredGZ =
    FILTER_ALPHA * gz +
    (1.0f - FILTER_ALPHA) * filteredGZ;

  // CURSOR MAPPING
  // HORIZONTAL = -GZ
  // VERTICAL   = -GX

  float dx =
    -filteredGZ * dt * MOUSE_SENSITIVITY;

  float dy =
    -filteredGX * dt * MOUSE_SENSITIVITY;

  // FRACTIONAL MOVEMENT ACCUMULATION
  remainderX += dx;
  remainderY += dy;

  int moveX = (int)remainderX;
  int moveY = (int)remainderY;

  if (moveX != 0 || moveY != 0) {
    remainderX -= moveX;
    remainderY -= moveY;

    // KEEP EACH MOVEMENT WITHIN SAFE REPORT SIZE
    if (moveX > 127) moveX = 127;
    if (moveX < -127) moveX = -127;

    if (moveY > 127) moveY = 127;
    if (moveY < -127) moveY = -127;

    if (mouse.isPaired()) {
      mouse.moveTo(moveX, moveY);
    }
  }
}

// =====================================================
// SETUP
// =====================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("PRO6-IOT-LABS");
  Serial.println("ESP32-C3 BLE AIR MOUSE");
  Serial.println("OLED DISABLED");
  Serial.println("================================");

  pinMode(BOOT_PIN, INPUT_PULLUP);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  Serial.println("INITIALIZING MPU6050...");

  if (!detectMPU()) {
    Serial.println("ERROR: MPU6050 NOT FOUND");
    Serial.println("CHECK SDA GPIO4 AND SCL GPIO5");

    while (true) {
      delay(1000);
    }
  }

  if (!initializeMPU()) {
    Serial.println("ERROR: MPU6050 INITIALIZATION FAILED");

    while (true) {
      delay(1000);
    }
  }

  calibrateGyro();

  // BLE CONFIGURATION
  mouse.setTxPower(8);
  mouse.setUpdateRate(HIDRate::Hz125);
  mouse.setLogLevel(HIDLogLevel::Normal);

  Serial.println("STARTING BLE MOUSE...");

  mouse.begin();

  Serial.println();
  Serial.println("================================");
  Serial.println("SYSTEM READY");
  Serial.println("BLE NAME: PRO6-IOT-LABS");
  Serial.println("SENSOR: MPU6050");
  Serial.println("OLED: REMOVED");
  Serial.println("================================");

  lastSampleTime = millis();
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {
  processButton();

  if (mouse.isPaired()) {
    processMouseMovement();
  } else {
    filteredGX = 0;
    filteredGZ = 0;
    remainderX = 0;
    remainderY = 0;

    // Release any held mouse button after disconnect
    if (holdActive) {
      mouse.releaseAll();
      holdActive = false;
    }
  }

  delay(1);
}
