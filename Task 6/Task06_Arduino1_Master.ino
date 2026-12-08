
#include <Wire.h>

// Car traffic light pins
const int carRed = 13;
const int carYellow = 12;
const int carGreen = 11;

// I2C address of Arduino 2
const byte slaveAddress = 8;

// Timing
const unsigned long greenTime = 10000;
const unsigned long yellowTime = 3000;
const unsigned long redTime = 5000;
const unsigned long safetyTime = 2000;
const unsigned long crossingTime = 5000;

// Traffic light states
const byte CAR_GREEN_WAIT = 0;
const byte CAR_YELLOW_PHASE = 1;
const byte CAR_RED_PHASE = 2;
const byte WAIT_CLEAR = 3;
const byte PEDESTRIAN_CROSSING = 4;
const byte SAFETY_AFTER = 5;

byte currentState = SAFETY_AFTER;

unsigned long previousMillis = 0;
unsigned long lastCommunication = 0;

bool pedestrianRequested = false;
bool crossingClear = false;

// Change state
void changeState(byte newState) {
  currentState = newState;
  previousMillis = millis();
}

// Control car traffic lights
void updateLights() {

  digitalWrite(carRed,
    currentState != CAR_GREEN_WAIT &&
    currentState != CAR_YELLOW_PHASE);

  digitalWrite(carYellow,
    currentState == CAR_YELLOW_PHASE);

  digitalWrite(carGreen,
    currentState == CAR_GREEN_WAIT);
}

void setup() {

  pinMode(carRed, OUTPUT);
  pinMode(carYellow, OUTPUT);
  pinMode(carGreen, OUTPUT);

  Wire.begin();
  Serial.begin(9600);

  updateLights();

  previousMillis = millis();
}

void loop() {

  unsigned long now = millis();

  // Communicate every 100 milliseconds
  if (now - lastCommunication < 100) {
    return;
  }

  lastCommunication = now;

  // Receive sensor data from Arduino 2
  byte received = Wire.requestFrom(
    slaveAddress, (byte)1
  );

  bool communicationOK = (received == 1);

  if (communicationOK) {

    byte data = Wire.read();

    pedestrianRequested = (data & 0x01);
    crossingClear = (data & 0x02);

  } else {

    pedestrianRequested = false;
    crossingClear = false;

    changeState(SAFETY_AFTER);
  }

  unsigned long elapsed =
    millis() - previousMillis;

  if (communicationOK) {

    switch (currentState) {

      case CAR_GREEN_WAIT:

        if (elapsed >= greenTime &&
            pedestrianRequested) {

          changeState(CAR_YELLOW_PHASE);
        }

        break;

      case CAR_YELLOW_PHASE:

        if (elapsed >= yellowTime) {

          changeState(CAR_RED_PHASE);
        }

        break;

      case CAR_RED_PHASE:

        if (elapsed >= redTime) {

          changeState(WAIT_CLEAR);
        }

        break;

      case WAIT_CLEAR:

        // Wait until no car is detected
        if (!crossingClear) {

          previousMillis = millis();

        } else if (elapsed >= safetyTime) {

          changeState(PEDESTRIAN_CROSSING);
        }

        break;

      case PEDESTRIAN_CROSSING:

        // Stop crossing if a car is detected
        if (!crossingClear) {

          changeState(WAIT_CLEAR);

        } else if (elapsed >= crossingTime) {

          changeState(SAFETY_AFTER);
        }

        break;

      case SAFETY_AFTER:

        if (elapsed >= safetyTime) {

          changeState(CAR_GREEN_WAIT);
        }

        break;
    }
  }

  // Check whether pedestrians may cross
  bool allowCrossing =
    communicationOK &&
    crossingClear &&
    currentState == PEDESTRIAN_CROSSING;

  // Send command to Arduino 2
  Wire.beginTransmission(slaveAddress);

  Wire.write((byte)(allowCrossing ? 3 : 0));

  byte error = Wire.endTransmission();

  // Communication failure
  if (error != 0) {

    changeState(SAFETY_AFTER);
  }

  // Update traffic lights
  updateLights();
}
