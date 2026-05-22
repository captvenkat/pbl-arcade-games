#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_SDA 8
#define OLED_SCL 9
#define OLED_ADDR 0x3C
#define OLED_WIDTH 128
#define OLED_HEIGHT 64

#define JOY_VRX 1
#define JOY_VRY 2
#define JOY_SW 4

#define JOY_CENTER_X 2235
#define JOY_CENTER_Y 2050
#define JOY_DEADZONE 350

#define CELL 4
#define GRID_X 0
#define GRID_Y 12
#define GRID_COLS 32
#define GRID_ROWS 13
#define MAX_SNAKE 100

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

uint8_t snakeX[MAX_SNAKE];
uint8_t snakeY[MAX_SNAKE];
uint8_t snakeLength = 4;
uint8_t foodX = 20;
uint8_t foodY = 6;
int dirX = 1;
int dirY = 0;
bool gameOver = false;
unsigned long lastStepMs = 0;
unsigned long lastInputMs = 0;

void resetGame();

void placeFood() {
  for (uint8_t tries = 0; tries < 80; tries++) {
    foodX = random(0, GRID_COLS);
    foodY = random(0, GRID_ROWS);
    bool blocked = false;
    for (uint8_t i = 0; i < snakeLength; i++) {
      if (snakeX[i] == foodX && snakeY[i] == foodY) {
        blocked = true;
        break;
      }
    }
    if (!blocked) return;
  }
}

void resetGame() {
  snakeLength = 4;
  uint8_t sx = GRID_COLS / 2;
  uint8_t sy = GRID_ROWS / 2;
  for (uint8_t i = 0; i < snakeLength; i++) {
    snakeX[i] = sx - i;
    snakeY[i] = sy;
  }
  dirX = 1;
  dirY = 0;
  gameOver = false;
  lastStepMs = millis();
  placeFood();
}

void readJoystick() {
  if (millis() - lastInputMs < 80) return;
  lastInputMs = millis();

  int x = analogRead(JOY_VRX);
  int y = analogRead(JOY_VRY);
  bool click = digitalRead(JOY_SW) == LOW;

  if (click && gameOver) {
    resetGame();
    return;
  }

  int dx = x - JOY_CENTER_X;
  int dy = y - JOY_CENTER_Y;

  if (abs(dx) < JOY_DEADZONE && abs(dy) < JOY_DEADZONE) return;

  if (abs(dx) > abs(dy)) {
    if (dx < 0 && dirX != 1) {
      dirX = -1;
      dirY = 0;
    } else if (dx > 0 && dirX != -1) {
      dirX = 1;
      dirY = 0;
    }
  } else {
    if (dy < 0 && dirY != 1) {
      dirX = 0;
      dirY = -1;
    } else if (dy > 0 && dirY != -1) {
      dirX = 0;
      dirY = 1;
    }
  }
}

void stepSnake() {
  if (gameOver || millis() - lastStepMs < 160) return;
  lastStepMs = millis();

  int newX = snakeX[0] + dirX;
  int newY = snakeY[0] + dirY;

  if (newX < 0 || newX >= GRID_COLS || newY < 0 || newY >= GRID_ROWS) {
    gameOver = true;
    return;
  }

  for (uint8_t i = 0; i < snakeLength; i++) {
    if (snakeX[i] == newX && snakeY[i] == newY) {
      gameOver = true;
      return;
    }
  }

  bool ate = (newX == foodX && newY == foodY);
  if (ate && snakeLength < MAX_SNAKE) {
    snakeLength++;
  }

  for (int i = snakeLength - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }

  snakeX[0] = newX;
  snakeY[0] = newY;

  if (ate) placeFood();
}

void drawGame() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("SNAKE");
  display.setCursor(58, 0);
  display.print("Score:");
  display.print(snakeLength - 4);

  display.drawRect(GRID_X, GRID_Y, GRID_COLS * CELL, GRID_ROWS * CELL, SSD1306_WHITE);

  display.fillRect(GRID_X + foodX * CELL + 1, GRID_Y + foodY * CELL + 1, 2, 2, SSD1306_WHITE);

  for (uint8_t i = 0; i < snakeLength; i++) {
    uint8_t px = GRID_X + snakeX[i] * CELL;
    uint8_t py = GRID_Y + snakeY[i] * CELL;
    if (i == 0) {
      display.fillRect(px, py, CELL, CELL, SSD1306_WHITE);
    } else {
      display.drawRect(px, py, CELL, CELL, SSD1306_WHITE);
    }
  }

  if (gameOver) {
    display.fillRect(24, 24, 80, 24, SSD1306_BLACK);
    display.drawRect(24, 24, 80, 24, SSD1306_WHITE);
    display.setCursor(38, 29);
    display.print("GAME OVER");
    display.setCursor(32, 39);
    display.print("Click restart");
  }

  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(JOY_SW, INPUT_PULLUP);
  analogReadResolution(12);
  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    while (true) delay(100);
  }

  randomSeed(analogRead(JOY_VRX) + analogRead(JOY_VRY) + micros());
  resetGame();
}

void loop() {
  readJoystick();
  stepSnake();
  drawGame();
  delay(25);
}

