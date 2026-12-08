
#include <Wire.h>

// Sensor pins
const int irPin = 3;
const int trigPin = 4;
const int echoPin = 5;

// Pedestrian traffic lights
const int pedRed = 10;
const int pedGreen = 9;

// I2C address
const byte slaveAddress = 8;

// Safety distance
const float safeDistance = 50.0;

// System variables
volatile bool pedestrianRequested = false;
volatile bool crossingClear = false;

volatile byte receivedCommand = 0;
volatile bool commandUpdated = false;

bool crossingPermission = false;

float distance = 0;

unsigned long lastMeasurement = 0;
unsigned long lastCommand = 0;

// Detect pedestrian using IR sensor
void detectIR() {
  pedestrianRequested = true;
}

// Measure ultrasonic distance
float measureDistance() {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration =
    pulseIn(echoPin, HIGH, 30000);

  // No echo received
  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2;
}

// Send sensor information to Arduino 1
void sendSensorData() {

  byte data = 0;

  if (pedestrianRequested) {
    data |= 0x01;
  }

  if (crossingClear) {
    data |= 0x02;
  }

  Wire.write(data);
}

// Receive commands from Arduino 1
void receiveCommand(int count) {

  while (Wire.available()) {

    receivedCommand = Wire.read();
    commandUpdated = true;

    if (receivedCommand & 0x02) {
      pedestrianRequested = false;
    }
  }
}

void setup() {

  pinMode(irPin, INPUT_PULLUP);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(pedRed, OUTPUT);
  pinMode(pedGreen, OUTPUT);

  digitalWrite(pedRed, HIGH);
  digitalWrite(pedGreen, LOW);

  Serial.begin(9600);

  // Initialize I2C
  Wire.begin(slaveAddress);
  Wire.onRequest(sendSensorData);
  Wire.onReceive(receiveCommand);

  // IR sensor interrupt
  attachInterrupt(
    digitalPinToInterrupt(irPin),
    detectIR,
    FALLING
  );

  // Check IR sensor at startup
  if (digitalRead(irPin) == LOW) {
    pedestrianRequested = true;
  }
}

void loop() {

  // Process received I2C commands
  noInterrupts();

  bool updated = commandUpdated;
  byte command = receivedCommand;
  commandUpdated = false;

  interrupts();

  if (updated) {
    crossingPermission = (command & 0x01);
    lastCommand = millis();
  }

  // Measure distance every 100 ms
  if (millis() - lastMeasurement >= 100) {

    lastMeasurement = millis();

    distance = measureDistance();

    // UPDATED LOGIC
    // No echo or distance above 50 cm = CLEAR
    // Classroom demonstration only

    crossingClear =
      (distance == -1 || distance > safeDistance);

    // Display sensor information
    Serial.print("IR Request: ");
    Serial.print(pedestrianRequested);

    Serial.print(" | Distance: ");

    if (distance == -1) {
      Serial.print("No echo");
    } else {
      Serial.print(distance);
      Serial.print(" cm");
    }

    Serial.print(" | Crossing: ");

    if (crossingClear) {
      Serial.println("CLEAR");
    } else {
      Serial.println("BLOCKED");
    }
  }

  // Check I2C communication
  bool communicationOK =
    millis() - lastCommand < 500;

  // Pedestrian green requires permission
  bool pedestrianGreen =
    crossingPermission &&
    crossingClear &&
    communicationOK;

  // Control pedestrian traffic lights
  digitalWrite(pedGreen, pedestrianGreen);
  digitalWrite(pedRed, !pedestrianGreen);
}
