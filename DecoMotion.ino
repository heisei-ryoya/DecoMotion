
#include <Adafruit_NeoPixel.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// ========================================
// PIN SETTINGS
// ========================================

#define LED_PIN 9
#define MOTOR_PIN 10

#define LED_COUNT 1
#define BRIGHTNESS 25

#define MOTOR_FREQ 1000
#define MOTOR_RESOLUTION 8

// ========================================
// BLE SETTINGS
// ========================================

#define DEVICE_NAME "Interactivesticker2"

#define SERVICE_UUID \
"12345678-1234-1234-1234-1234567890ab"

#define CHARACTERISTIC_UUID \
"abcdefab-1234-1234-1234-abcdefabcdef"

// ========================================
// OBJECTS
// ========================================

Adafruit_NeoPixel strip(
  LED_COUNT,
  LED_PIN,
  NEO_GRB + NEO_KHZ800
);

BLEServer* pServer = nullptr;

volatile bool deviceConnected = false;
volatile bool restartAdvertising = false;

String mode = "OFF";

unsigned long motorStart = 0;
unsigned long motorDuration = 0;

bool motorActive = false;
bool pwmReady = false;

// ========================================
// LED CONTROL
// ========================================

void setColor(int r, int g, int b) {

  strip.setPixelColor(
    0,
    strip.Color(r, g, b)
  );

  strip.show();
}

// ========================================
// MOTOR CONTROL
// ========================================

void stopMotor() {

  if (pwmReady) {
    ledcWrite(MOTOR_PIN, 0);
  }

  motorActive = false;

  Serial.println("Motor OFF");
}

void startMotor(int strength,
                unsigned long duration) {

  if (!pwmReady) {
    Serial.println("PWM ERROR");
    return;
  }

  strength = constrain(strength, 0, 255);
  duration = min(duration, 2000UL);

  ledcWrite(MOTOR_PIN, strength);

  motorStart = millis();
  motorDuration = duration;
  motorActive = true;

  Serial.print("Motor ON: ");
  Serial.print(strength);
  Serial.print(" / ");
  Serial.print(duration);
  Serial.println(" ms");
}

void updateMotor() {

  if (motorActive &&
      millis() - motorStart >= motorDuration) {

    stopMotor();
  }
}

// ========================================
// COMMAND CONTROL
// ========================================

void handleCommand(String cmd) {

  cmd.trim();
  cmd.toUpperCase();

  Serial.println("Received: " + cmd);

  // VIBRATION ONLY

  if (cmd == "VIB") {

    startMotor(255, 500);

  } else if (cmd == "VIB_LOW") {

    startMotor(100, 500);

  } else if (cmd == "VIB_MEDIUM") {

    startMotor(180, 500);

  } else if (cmd == "VIB_HIGH") {

    startMotor(255, 500);

  } else if (cmd == "VIB_LONG") {

    startMotor(255, 2000);

  } else if (cmd == "VIB_OFF") {

    stopMotor();

  // LIGHT + VIBRATION

  } else if (cmd == "LOVE_VIB") {

    mode = "LOVE";
    startMotor(180, 500);

  } else if (cmd == "ALERT_VIB") {

    mode = "ALERT";
    startMotor(255, 800);

  // STOP EVERYTHING

  } else if (
    cmd == "STOP" ||
    cmd == "OFF" ||
    cmd == "IDLE"
  ) {

    mode = "OFF";
    stopMotor();

  // LED ONLY

  } else if (
    cmd == "ON" ||
    cmd == "MOON" ||
    cmd == "START"
  ) {

    mode = "ORANGE";

  } else if (
    cmd == "RED" ||
    cmd == "GREEN" ||
    cmd == "BLUE" ||
    cmd == "WHITE" ||
    cmd == "ORANGE" ||
    cmd == "LOVE" ||
    cmd == "HAPPY" ||
    cmd == "CALM" ||
    cmd == "ALERT" ||
    cmd == "RAINBOW" ||
    cmd == "BREATH"
  ) {

    mode = cmd;

  } else {

    Serial.println("Unknown command");
  }
}

// ========================================
// BLE CALLBACKS
// ========================================

class ServerCallbacks :
  public BLEServerCallbacks {

  void onConnect(BLEServer* server) override {

    deviceConnected = true;

    Serial.println("BLE Connected");
  }

  void onDisconnect(BLEServer* server) override {

    deviceConnected = false;
    restartAdvertising = true;

    Serial.println("BLE Disconnected");
  }
};

class CharacteristicCallbacks :
  public BLECharacteristicCallbacks {

  void onWrite(
    BLECharacteristic* characteristic
  ) override {

    String value = characteristic->getValue();

    if (value.length() > 0) {

      handleCommand(value);
    }
  }
};

// ========================================
// LED ANIMATION
// ========================================

void updateLED() {

  unsigned long t = millis();

  float breath =
    (sin(t / 700.0) + 1.0) / 2.0;

  if (mode == "OFF") {

    setColor(0, 0, 0);

  } else if (mode == "ORANGE") {

    setColor(255, 80, 0);

  } else if (mode == "RED") {

    setColor(255, 0, 0);

  } else if (mode == "GREEN") {

    setColor(0, 255, 0);

  } else if (mode == "BLUE") {

    setColor(0, 0, 255);

  } else if (mode == "WHITE") {

    setColor(255, 255, 255);

  } else if (mode == "LOVE") {

    setColor(
      255 * breath,
      25 * breath,
      100 * breath
    );

  } else if (mode == "CALM") {

    setColor(
      0,
      150 * breath,
      255 * breath
    );

  } else if (mode == "BREATH") {

    setColor(
      255 * breath,
      80 * breath,
      0
    );

  } else if (mode == "HAPPY") {

    if ((t / 300) % 2 == 0) {

      setColor(255, 100, 0);

    } else {

      setColor(0, 0, 0);
    }

  } else if (mode == "ALERT") {

    if ((t / 150) % 2 == 0) {

      setColor(255, 0, 0);

    } else {

      setColor(0, 0, 0);
    }

  } else if (mode == "RAINBOW") {

    uint16_t hue = (t * 20) % 65536;

    strip.setPixelColor(
      0,
      strip.gamma32(strip.ColorHSV(hue))
    );

    strip.show();
  }
}

// ========================================
// SETUP
// ========================================

void setup() {

  Serial.begin(115200);

  // Motor initialization

  pinMode(MOTOR_PIN, OUTPUT);
  digitalWrite(MOTOR_PIN, LOW);

  pwmReady = ledcAttach(
    MOTOR_PIN,
    MOTOR_FREQ,
    MOTOR_RESOLUTION
  );

  if (pwmReady) {

    Serial.println("PWM Ready");

  } else {

    Serial.println("PWM Attach Failed");
  }

  stopMotor();

  // LED initialization

  strip.begin();
  strip.setBrightness(BRIGHTNESS);

  setColor(0, 0, 0);

  // BLE initialization

  BLEDevice::init(DEVICE_NAME);

  pServer = BLEDevice::createServer();

  pServer->setCallbacks(
    new ServerCallbacks()
  );

  BLEService* service =
    pServer->createService(SERVICE_UUID);

  BLECharacteristic* characteristic =
    service->createCharacteristic(

      CHARACTERISTIC_UUID,

      BLECharacteristic::PROPERTY_READ |
      BLECharacteristic::PROPERTY_WRITE |
      BLECharacteristic::PROPERTY_WRITE_NR

    );

  characteristic->setCallbacks(
    new CharacteristicCallbacks()
  );

  characteristic->setValue("READY");

  service->start();

  BLEAdvertising* advertising =
    BLEDevice::getAdvertising();

  advertising->addServiceUUID(SERVICE_UUID);
  advertising->setScanResponse(true);

  BLEDevice::startAdvertising();

  Serial.println("======================");
  Serial.println("Interactive Sticker Ready");
  Serial.println("BLE: moodsticker");
  Serial.println("======================");
}

// ========================================
// LOOP
// ========================================

void loop() {

  if (restartAdvertising) {

    restartAdvertising = false;

    stopMotor();

    mode = "OFF";

    BLEDevice::startAdvertising();

    Serial.println("Advertising restarted");
  }

  updateLED();
  updateMotor();

  delay(20);
}
