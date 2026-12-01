
#include <Wire.h>

const int pedRed = 10;
const int pedGreen = 9;
const int pedButton = 2;

volatile byte pedestrianRequest = 0;
volatile byte pedestrianCommand = 0;

// Arduino 1 asks for button status
void sendRequest() {
  Wire.write(pedestrianRequest);
  pedestrianRequest = 0;
}

// Arduino 1 sends pedestrian light command
void receiveCommand(int count) {
  if (Wire.available()) {
    pedestrianCommand = Wire.read();
  }
  while (Wire.available()) Wire.read();
}

void setup() {
  pinMode(pedRed, OUTPUT);
  pinMode(pedGreen, OUTPUT);
  pinMode(pedButton, INPUT_PULLUP);

  digitalWrite(pedRed, HIGH);
  digitalWrite(pedGreen, LOW);

  Wire.begin(0x08);
  Wire.onRequest(sendRequest);
  Wire.onReceive(receiveCommand);
}

void loop() {
  static bool lastReading = HIGH;
  static bool stableState = HIGH;
  static unsigned long lastChange = 0;

  bool reading = digitalRead(pedButton);

  if (reading != lastReading) {
    lastChange = millis();
  }

  if (millis() - lastChange >= 30) {
    if (reading != stableState) {
      stableState = reading;

      if (stableState == LOW) {
        pedestrianRequest = 1;
      }
    }
  }

  lastReading = reading;

  byte command;
  noInterrupts();
  command = pedestrianCommand;
  interrupts();

  // 1 = crossing allowed, 0 = wait
  digitalWrite(pedRed, command == 1 ? LOW : HIGH);
  digitalWrite(pedGreen, command == 1 ? HIGH : LOW);
}
