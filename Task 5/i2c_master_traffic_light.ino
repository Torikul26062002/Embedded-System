
#include <Wire.h>

const int carRed = 13;
const int carYellow = 12;
const int carGreen = 11;

const byte pedestrianArduino = 0x08;

// Original timings
const unsigned long greenTime = 10000;
const unsigned long yellowTime = 3000;
const unsigned long redTime = 5000;
const unsigned long safetyTime = 2000;
const unsigned long crossingTime = 5000;

enum TrafficState {
  CAR_GREEN_WAIT,
  CAR_YELLOW_PHASE,
  CAR_RED_PHASE,
  SAFETY_BEFORE,
  PEDESTRIAN_CROSSING,
  SAFETY_AFTER
};

TrafficState currentState = CAR_GREEN_WAIT;

unsigned long previousMillis = 0;
unsigned long lastPoll = 0;
bool pedestrianRequested = false;

void setCarLights(bool red, bool yellow, bool green) {
  digitalWrite(carRed, red);
  digitalWrite(carYellow, yellow);
  digitalWrite(carGreen, green);
}

void setPedestrianCrossing(bool allowed) {
  Wire.beginTransmission(pedestrianArduino);
  Wire.write(allowed ? 1 : 0);
  Wire.endTransmission();
}

void checkPedestrianRequest() {
  Wire.requestFrom(pedestrianArduino, (uint8_t)1);

  if (Wire.available()) {
    byte request = Wire.read();

    if (request == 1 &&
        currentState != PEDESTRIAN_CROSSING &&
        currentState != SAFETY_AFTER) {
      pedestrianRequested = true;
      Serial.println("Pedestrian request received");
    }
  }
}

void setup() {
  Serial.begin(9600);
  Wire.begin();

  pinMode(carRed, OUTPUT);
  pinMode(carYellow, OUTPUT);
  pinMode(carGreen, OUTPUT);

  setCarLights(LOW, LOW, HIGH);
  setPedestrianCrossing(false);

  previousMillis = millis();
}

void loop() {
  unsigned long currentMillis = millis();

  // Poll Arduino 2 every 50 ms
  if (currentMillis - lastPoll >= 50) {
    lastPoll = currentMillis;
    checkPedestrianRequest();
  }

  switch (currentState) {

    case CAR_GREEN_WAIT:
      setCarLights(LOW, LOW, HIGH);

      if (currentMillis - previousMillis >= greenTime) {
        previousMillis = currentMillis;
        currentState = CAR_YELLOW_PHASE;
      }
      break;

    case CAR_YELLOW_PHASE:
      setCarLights(LOW, HIGH, LOW);

      if (currentMillis - previousMillis >= yellowTime) {
        previousMillis = currentMillis;
        currentState = CAR_RED_PHASE;
      }
      break;

    case CAR_RED_PHASE:
      setCarLights(HIGH, LOW, LOW);

      if (currentMillis - previousMillis >= redTime) {
        previousMillis = currentMillis;

        if (pedestrianRequested) {
          pedestrianRequested = false;
          currentState = SAFETY_BEFORE;
        } else {
          currentState = CAR_GREEN_WAIT;
        }
      }
      break;

    case SAFETY_BEFORE:
      setCarLights(HIGH, LOW, LOW);

      if (currentMillis - previousMillis >= safetyTime) {
        previousMillis = currentMillis;
        setPedestrianCrossing(true);
        currentState = PEDESTRIAN_CROSSING;
      }
      break;

    case PEDESTRIAN_CROSSING:
      setCarLights(HIGH, LOW, LOW);

      if (currentMillis - previousMillis >= crossingTime) {
        previousMillis = currentMillis;
        setPedestrianCrossing(false);
        currentState = SAFETY_AFTER;
      }
      break;

    case SAFETY_AFTER:
      setCarLights(HIGH, LOW, LOW);

      if (currentMillis - previousMillis >= safetyTime) {
        previousMillis = currentMillis;
        currentState = CAR_GREEN_WAIT;
      }
      break;
  }
}
