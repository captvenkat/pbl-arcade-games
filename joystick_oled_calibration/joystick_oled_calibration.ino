#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED pins
#define OLED_SDA 8
#define OLED_SCL 9
#define OLED_ADDR 0x3C
#define OLED_WIDTH 128
#define OLED_HEIGHT 64

// Joystick pins
#define JOY_VRX 1
#define JOY_VRY 2
#define JOY_SW 4

#define SAMPLE_TIME_MS 1800
#define JOY_DEADZONE 260

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

struct JoyPoint {
  int x;
  int y;
};

JoyPoint centerPoint = {2048, 2048};
JoyPoint upPoint = {2048, 4095};
JoyPoint downPoint = {2048, 0};
JoyPoint leftPoint = {0, 2048};
JoyPoint rightPoint = {4095, 2048};

bool lastButton = false;

void showMessage(String line1, String line2, String line3 = "") {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 8);
  display.print(line1);
  display.setCursor(0, 26);
  display.print(line2);
  display.setCursor(0, 44);
  display.print(line3);
  display.display();
}

JoyPoint sampleJoystick(String title, String instruction) {
  showMessage(title, instruction, "Hold steady...");
  delay(700);

  long sumX = 0;
  long sumY = 0;
  int count = 0;
  unsigned long start = millis();

  while (millis() - start < SAMPLE_TIME_MS) {
    int x = analogRead(JOY_VRX);
    int y = analogRead(JOY_VRY);

    sumX += x;
    sumY += y;
    count++;

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print(title);
    display.setCursor(0, 14);
    display.print(instruction);
    display.setCursor(0, 32);
    display.print("X:");
    display.print(x);
    display.print(" Y:");
    display.print(y);
    display.setCursor(0, 48);
    display.print("Sampling...");
    display.display();

    delay(40);
  }

  JoyPoint point;
  point.x = sumX / count;
  point.y = sumY / count;
  return point;
}

long scoreDirection(int dx, int dy, JoyPoint point) {
  long vx = point.x - centerPoint.x;
  long vy = point.y - centerPoint.y;
  return dx * vx + dy * vy;
}

String getDirection(int x, int y, bool clicked) {
  if (clicked) return "CLICK";

  int dx = x - centerPoint.x;
  int dy = y - centerPoint.y;

  if ((abs(dx) + abs(dy)) < JOY_DEADZONE) {
    return "CENTER";
  }

  long upScore = scoreDirection(dx, dy, upPoint);
  long downScore = scoreDirection(dx, dy, downPoint);
  long leftScore = scoreDirection(dx, dy, leftPoint);
  long rightScore = scoreDirection(dx, dy, rightPoint);

  String best = "UP";
  long bestScore = upScore;

  if (downScore > bestScore) {
    bestScore = downScore;
    best = "DOWN";
  }
  if (leftScore > bestScore) {
    bestScore = leftScore;
    best = "LEFT";
  }
  if (rightScore > bestScore) {
    best = "RIGHT";
  }

  return best;
}

void calibrateJoystick() {
  centerPoint = sampleJoystick("CALIBRATE 1/5", "Leave CENTER");
  upPoint = sampleJoystick("CALIBRATE 2/5", "Move UP");
  downPoint = sampleJoystick("CALIBRATE 3/5", "Move DOWN");
  leftPoint = sampleJoystick("CALIBRATE 4/5", "Move LEFT");
  rightPoint = sampleJoystick("CALIBRATE 5/5", "Move RIGHT");
  showMessage("Calibration done", "Live test starts", "Move joystick");
  delay(900);
}

bool buttonPressedEvent() {
  bool now = digitalRead(JOY_SW) == LOW;
  bool event = now && !lastButton;
  lastButton = now;
  return event;
}

void drawLiveScreen(int x, int y, bool clicked, String direction) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("Joystick Calibrated");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 16);
  display.print("VRX:");
  display.print(x);
  display.print(" CX:");
  display.print(centerPoint.x);

  display.setCursor(0, 28);
  display.print("VRY:");
  display.print(y);
  display.print(" CY:");
  display.print(centerPoint.y);

  display.setCursor(0, 40);
  display.print("SW:");
  display.print(clicked ? "CLICK" : "OPEN");

  display.setCursor(0, 52);
  display.print("DIR:");
  display.print(direction);

  display.display();
}

void setup() {
  Serial.begin(115200);

  pinMode(JOY_SW, INPUT_PULLUP);
  analogReadResolution(12);

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found. Check SDA/SCL/VCC/GND.");
    while (true) {
      delay(100);
    }
  }

  calibrateJoystick();
}

void loop() {
  if (buttonPressedEvent()) {
    calibrateJoystick();
  }

  int x = analogRead(JOY_VRX);
  int y = analogRead(JOY_VRY);
  bool clicked = digitalRead(JOY_SW) == LOW;
  String direction = getDirection(x, y, clicked);

  Serial.print("VRX=");
  Serial.print(x);
  Serial.print(" VRY=");
  Serial.print(y);
  Serial.print(" SW=");
  Serial.print(clicked ? "CLICK" : "OPEN");
  Serial.print(" DIR=");
  Serial.println(direction);

  drawLiveScreen(x, y, clicked, direction);
  delay(80);
}

