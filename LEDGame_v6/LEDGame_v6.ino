#include <Adafruit_NeoPixel.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <SPI.h>

// ----- TFT Setup -----
#define TFT_CS   10
#define TFT_DC    9
#define TFT_RST   2
#define light_value 100

Adafruit_ILI9341 display = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);
#define SCREEN_WIDTH  320
#define SCREEN_HEIGHT 240

// ----- Pins -----
#define LED_PIN1     7
#define LED_PIN2     6
#define LED_PIN3     5
#define LED_PIN4     4

#define SENSOR_PIN1  A0
#define SENSOR_PIN2  A1
#define SENSOR_PIN3  A2
#define SENSOR_PIN4  A3

// ----- Game Config -----
#define NUM_PIXELS     45
#define LOCKOUT_TIME    200
#define HYSTERESIS      20  // To prevent small fluctuations from triggering

Adafruit_NeoPixel ring1(NUM_PIXELS, LED_PIN1, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel ring2(NUM_PIXELS, LED_PIN2, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel ring3(NUM_PIXELS, LED_PIN3, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel ring4(NUM_PIXELS, LED_PIN4, NEO_GRB + NEO_KHZ800);

// ----- Thresholds (can be changed via Serial) -----
int threshold1 = 550;
int threshold2 = 700;
int threshold3 = 650;
int threshold4 = 800;

// ----- State -----
bool hit1 = false, hit2 = false, hit3 = false, hit4 = false;
bool smile1 = false, smile2 = false, smile3 = false, smile4 = false;
unsigned long smileStart1 = 0, smileStart2 = 0, smileStart3 = 0, smileStart4 = 0;
unsigned long lastTrigger1 = 0, lastTrigger2 = 0, lastTrigger3 = 0, lastTrigger4 = 0;

int score = 0;

// ----- Function Prototypes -----
void drawEvilSmiley();
void drawScore();
void setAll(Adafruit_NeoPixel &ring, uint8_t r, uint8_t g, uint8_t b);
void triggerPad(Adafruit_NeoPixel &ring, bool &hit, bool &smile, unsigned long &sTime);
void updatePad(Adafruit_NeoPixel &ring, bool &hit, bool &smile, unsigned long &sTime);
uint32_t Wheel(byte WheelPos);
void colorSpiralExplosion(int cycles, int delayTime);
void fireworkSequence();
void flashAllGreenTwice();
void resetGame();
void blink(Adafruit_NeoPixel &ring, int times);
void chase(Adafruit_NeoPixel &ring);
void showSmile(Adafruit_NeoPixel &ring);

// ----- SETUP -----
void setup() {
  Serial.begin(9600);

  display.begin();
  display.setRotation(1);
  display.fillScreen(ILI9341_BLACK);
  drawEvilSmiley();
  drawScore();

  ring1.begin(); ring2.begin(); ring3.begin(); ring4.begin();
  ring1.setBrightness(light_value);
  ring2.setBrightness(light_value);
  ring3.setBrightness(light_value);
  ring4.setBrightness(light_value);

  setAll(ring1, 255, 0, 0);
  setAll(ring2, 255, 0, 0);
  setAll(ring3, 255, 0, 0);
  setAll(ring4, 255, 0, 0);
}

// ----- LOOP -----
void loop() {
  // Read raw sensor values
  int val1 = analogRead(SENSOR_PIN1);
  int val2 = analogRead(SENSOR_PIN2);
  int val3 = analogRead(SENSOR_PIN3);
  int val4 = analogRead(SENSOR_PIN4);

  // Print raw readings to Serial
  Serial.print("S1:"); Serial.print(val1); Serial.print(" | ");
  Serial.print("S2:"); Serial.print(val2); Serial.print(" | ");
  Serial.print("S3:"); Serial.print(val3); Serial.print(" | ");
  Serial.print("S4:"); Serial.println(val4);

  unsigned long now = millis();

  // Check each pad separately using threshold + hysteresis
  if (!hit1 && val1 < threshold1 && now - lastTrigger1 > LOCKOUT_TIME) {
    triggerPad(ring1, hit1, smile1, smileStart1);
    lastTrigger1 = now;
  }
  if (!hit2 && val2 < threshold2 && now - lastTrigger2 > LOCKOUT_TIME) {
    triggerPad(ring2, hit2, smile2, smileStart2);
    lastTrigger2 = now;
  }
  if (!hit3 && val3 < threshold3 && now - lastTrigger3 > LOCKOUT_TIME) {
    triggerPad(ring3, hit3, smile3, smileStart3);
    lastTrigger3 = now;
  }
  if (!hit4 && val4 < threshold4 && now - lastTrigger4 > LOCKOUT_TIME) {
    triggerPad(ring4, hit4, smile4, smileStart4);
    lastTrigger4 = now;
  }

  // Update pads (smiley animation -> stay green)
  updatePad(ring1, hit1, smile1, smileStart1);
  updatePad(ring2, hit2, smile2, smileStart2);
  updatePad(ring3, hit3, smile3, smileStart3);
  updatePad(ring4, hit4, smile4, smileStart4);

  // WIN CONDITION: all pads hit
  if (hit1 && hit2 && hit3 && hit4) {
    colorSpiralExplosion(20, 50);
    fireworkSequence();
    flashAllGreenTwice();
    resetGame();
  }

  // Handle Serial input for threshold changes
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    int sep = input.indexOf(':');
    if (sep > 0) {
      int sensor = input.substring(0, sep).toInt();
      int value = input.substring(sep + 1).toInt();
      switch(sensor) {
        case 1: threshold1 = value; Serial.println("Threshold 1 updated"); break;
        case 2: threshold2 = value; Serial.println("Threshold 2 updated"); break;
        case 3: threshold3 = value; Serial.println("Threshold 3 updated"); break;
        case 4: threshold4 = value; Serial.println("Threshold 4 updated"); break;
      }
    }
  }

  delay(10); // Small delay to stabilize Serial print
}

// ----- PAD LOGIC -----
void triggerPad(Adafruit_NeoPixel &ring, bool &hit, bool &smile, unsigned long &sTime) {
  blink(ring, 5);
  chase(ring);
  blink(ring, 5);
  showSmile(ring);
  sTime = millis();
  hit = true;
  smile = true;
}

void updatePad(Adafruit_NeoPixel &ring, bool &hit, bool &smile, unsigned long &sTime) {
  if (smile && millis() - sTime >= 1000) {
    setAll(ring, 0, 255, 0); // stay green
    smile = false;
  }
}

// ----- LED EFFECTS -----
void setAll(Adafruit_NeoPixel &ring, uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < ring.numPixels(); i++)
    ring.setPixelColor(i, ring.Color(r, g, b));
  ring.show();
}

void blink(Adafruit_NeoPixel &ring, int times) {
  for (int i = 0; i < times; i++) {
    setAll(ring, 0, 255, 0);
    delay(100);
    setAll(ring, 0, 0, 0);
    delay(100);
  }
}

void chase(Adafruit_NeoPixel &ring) {
  for (int i = 0; i < ring.numPixels(); i++) {
    ring.clear();
    ring.setPixelColor(i, ring.Color(0, 255, 0));
    ring.show();
    delay(40);
  }
}

void showSmile(Adafruit_NeoPixel &ring) {
  ring.clear();
  if (ring.numPixels() > 39) {
    ring.setPixelColor(5, ring.Color(0, 255, 0));
    ring.setPixelColor(39, ring.Color(0, 255, 0));
  }
  for (int i = 15; i <= 29 && i < ring.numPixels(); i++)
    ring.setPixelColor(i, ring.Color(0, 255, 0));
  ring.show();
}

// ----- TFT DISPLAY -----
void drawScore() {
  display.fillRect(0, 0, 130, 30, ILI9341_BLACK);
  display.setCursor(5, 5);
  display.setTextColor(ILI9341_YELLOW);
  display.setTextSize(2);
  display.print("Score: ");
  display.print(score);
}

void drawEvilSmiley() {
  display.fillScreen(ILI9341_BLACK);
  int cx = SCREEN_WIDTH / 2;
  int cy = SCREEN_HEIGHT / 2;
  int r = 80;
  int spike = 25;
  display.drawCircle(cx, cy, r, ILI9341_WHITE);
  display.drawLine(cx, cy - r, cx, cy - r - spike, ILI9341_WHITE);
  display.drawLine(cx, cy + r, cx, cy + r + spike, ILI9341_WHITE);
  display.drawLine(cx - r, cy, cx - r - spike, cy, ILI9341_WHITE);
  display.drawLine(cx + r, cy, cx + r + spike, cy, ILI9341_WHITE);
  display.fillCircle(cx - 30, cy - 25, 10, ILI9341_WHITE);
  display.fillCircle(cx + 30, cy - 25, 10, ILI9341_WHITE);
}

// ----- ANIMATIONS -----
uint32_t Wheel(byte WheelPos) {
  WheelPos = 255 - WheelPos;
  if (WheelPos < 85)
    return ring1.Color(255 - WheelPos * 3, 0, WheelPos * 3);
  else if (WheelPos < 170) {
    WheelPos -= 85;
    return ring1.Color(0, WheelPos * 3, 255 - WheelPos * 3);
  }
  WheelPos -= 170;
  return ring1.Color(WheelPos * 3, 255 - WheelPos * 3, 0);
}

void colorSpiralExplosion(int cycles, int delayTime) {
  for (int c = 0; c < cycles; c++) {
    for (int i = 0; i < NUM_PIXELS; i++) {
      uint32_t color = Wheel((i * 256 / NUM_PIXELS + c * 10) & 255);
      ring1.setPixelColor(i, color);
      ring2.setPixelColor(i, color);
      ring3.setPixelColor(i, color);
      ring4.setPixelColor(i, color);
    }
    ring1.show(); ring2.show(); ring3.show(); ring4.show();
    delay(delayTime);
  }
}

void fireworkSequence() {
  colorSpiralExplosion(10, 30);
}

void flashAllGreenTwice() {
  for (int i = 0; i < 2; i++) {
    setAll(ring1, 0, 255, 0);
    setAll(ring2, 0, 255, 0);
    setAll(ring3, 0, 255, 0);
    setAll(ring4, 0, 255, 0);
    delay(500);
    setAll(ring1, 0, 0, 0);
    setAll(ring2, 0, 0, 0);
    setAll(ring3, 0, 0, 0);
    setAll(ring4, 0, 0, 0);
    delay(500);
  }
}

void resetGame() {
  hit1 = hit2 = hit3 = hit4 = false;
  smile1 = smile2 = smile3 = smile4 = false;
  setAll(ring1, 255, 0, 0);
  setAll(ring2, 255, 0, 0);
  setAll(ring3, 255, 0, 0);
  setAll(ring4, 255, 0, 0);
  drawEvilSmiley();
}