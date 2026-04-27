#include <Servo.h>

// Pin assignments
const int green1 = 2;
const int red1 = 3;
const int green2 = 4;
const int red2 = 5;
const int buttonPin = 6;
const int buzzer = 7;
const int servoPin = 8;

Servo gateServo;

// Variables
bool activateMode = false;
unsigned long lastSwitch = 0;
int lightState = 0;
unsigned long activateStart = 0;

// Timing
const unsigned long normalInterval = 15000;   // 15 seconds
const unsigned long activateDuration = 5000;  // 5 seconds

void setup() {
  pinMode(green1, OUTPUT);
  pinMode(red1, OUTPUT);
  pinMode(green2, OUTPUT);
  pinMode(red2, OUTPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);

  gateServo.attach(servoPin);
  gateServo.write(0); // Gate closed

  switchToNormal(0); // Start with initial state
}

void loop() {
  static bool lastButtonState = HIGH;
  bool buttonState = digitalRead(buttonPin);

  // Detect button press (falling edge)
  if (lastButtonState == HIGH && buttonState == LOW) {
    delay(200); // Debounce
    activateMode = true;
    activateStart = millis();
    switchToActivate();
  }
  lastButtonState = buttonState;

  // Activate mode (emergency)
  if (activateMode) {
    if (millis() - activateStart >= activateDuration) {
      activateMode = false;
      lastSwitch = millis();
      switchToNormal(lightState);
    }
  }
  // Normal traffic mode
  else {
    if (millis() - lastSwitch >= normalInterval) {
      lightState = 1 - lightState; // Toggle between 0 and 1
      lastSwitch = millis();
      switchToNormal(lightState);
    }
  }
}

// Emergency mode
void switchToActivate() {
  digitalWrite(red1, HIGH);
  digitalWrite(green1, LOW);

  digitalWrite(red2, HIGH);
  digitalWrite(green2, LOW);

  digitalWrite(buzzer, HIGH);   // Buzzer ON
  gateServo.write(90);          // Gate OPEN
}

// Normal traffic mode
void switchToNormal(int state) {
  digitalWrite(buzzer, LOW);    // Buzzer OFF
  gateServo.write(0);           // Gate CLOSED

  if (state == 0) {
    digitalWrite(green1, HIGH);
    digitalWrite(red1, LOW);

    digitalWrite(green2, LOW);
    digitalWrite(red2, HIGH);
  } else {
    digitalWrite(green1, LOW);
    digitalWrite(red1, HIGH);

    digitalWrite(green2, HIGH);
    digitalWrite(red2, LOW);
  }
}