#include <SPI.h>
#include <Servo.h>   // FIX: use Servo.h on Mega

//Joystick gang where base was x and shoulder y directional axis
int xPin = A4; //analog
int yPin = A5;
int switchPin = 2;

int xVal;
int yVal;
int switchState;

int right = 0;
int left = 0;
int up = 90;
int down = 90;

//servo gang
int baseServoPin = 8;
int shoulderServoPin = 11;

Servo baseServo;        
Servo shoulderServo;

int baseServoPos = 0;        
int shoulderServoPos = (90);

void setup() {
  Serial.begin(9600);

  baseServo.attach(baseServoPin);
  shoulderServo.attach(shoulderServoPin);

  baseServo.write(baseServoPos);
  shoulderServo.write(shoulderServoPos);

  pinMode(xPin, INPUT);
  pinMode(yPin, INPUT);
  pinMode(switchPin, INPUT_PULLUP);
}

void loop() {

  // ----- JOYSTICK -----
  xVal = analogRead(xPin);
  yVal = analogRead(yPin);

  if (xVal >= 700) {
    if (baseServoPos < 180) baseServoPos++;
  } else if (xVal <= 400) {
    if (baseServoPos > 0) baseServoPos--;
  }

  if (yVal >= 700) {
    if (shoulderServoPos < 180) shoulderServoPos++;
  } else if (yVal <= 400) {
    if (shoulderServoPos > 0) shoulderServoPos--;
  }

  baseServo.write(baseServoPos);
  shoulderServo.write(shoulderServoPos);

  delay(10);
}