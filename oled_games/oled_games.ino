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

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

enum ScreenMode {
  MENU,
  SNAKE,
  FLAPPY,
  CAR_DODGE,
  MINI_GAME
};

ScreenMode mode = MENU;
uint8_t menuIndex = 0;
uint8_t menuTop = 0;
unsigned long lastMenuMoveMs = 0;
bool lastClick = false;

const char *MENU_ITEMS[] = {
  "Snake Game", "Flappy Game", "Car Dodge", "Pong", "Breakout", "Space Dodge",
  "Catch", "Runner", "Maze", "Shooter", "Reaction", "Target", "Race"
};
const uint8_t MENU_COUNT = sizeof(MENU_ITEMS) / sizeof(MENU_ITEMS[0]);

// ---------------- Snake ----------------
#define CELL 4
#define GRID_X 0
#define GRID_Y 12
#define GRID_COLS 32
#define GRID_ROWS 13
#define MAX_SNAKE 100

uint8_t snakeX[MAX_SNAKE];
uint8_t snakeY[MAX_SNAKE];
uint8_t snakeLength = 4;
uint8_t foodX = 20;
uint8_t foodY = 6;
int snakeDirX = 1;
int snakeDirY = 0;
bool snakeGameOver = false;
unsigned long lastSnakeStepMs = 0;
unsigned long lastSnakeInputMs = 0;

// ---------------- Flappy ----------------
float birdY = 30;
float birdVelocity = 0;
int pipeX = 128;
int pipeGapY = 28;
uint16_t flappyScore = 0;
bool flappyGameOver = false;
unsigned long lastFlappyStepMs = 0;
unsigned long lastFlapMs = 0;

// ---------------- Car Dodge ----------------
#define ROAD_LEFT 28
#define ROAD_RIGHT 100
#define LANE_COUNT 3
#define CAR_W 10
#define CAR_H 8

uint8_t playerLane = 1;
int enemyLane = 0;
int enemyY = -10;
uint16_t carScore = 0;
bool carGameOver = false;
unsigned long lastCarStepMs = 0;
unsigned long lastCarInputMs = 0;

// ---------------- Ten extra mini games ----------------
uint8_t miniKind = 0;
int miniPlayerX = 60;
int miniPlayerY = 54;
int miniObjX = 64;
int miniObjY = 20;
int miniObj2X = 20;
int miniObj2Y = 20;
int miniVX = 2;
int miniVY = 2;
uint16_t miniScore = 0;
bool miniGameOver = false;
bool miniWaiting = false;
unsigned long miniLastStepMs = 0;
unsigned long miniStartMs = 0;
uint8_t mazeX = 0;
uint8_t mazeY = 0;

const uint8_t MAZE_W = 10;
const uint8_t MAZE_H = 6;
const char *MAZE_MAP[MAZE_H] = {
  "..........",
  ".####.###.",
  ".#....#...",
  ".#.####.#.",
  "...#....#.",
  "##...##..."
};

bool clicked() {
  bool now = digitalRead(JOY_SW) == LOW;
  bool event = now && !lastClick;
  lastClick = now;
  return event;
}

int joyDx() {
  return analogRead(JOY_VRX) - JOY_CENTER_X;
}

int joyDy() {
  return analogRead(JOY_VRY) - JOY_CENTER_Y;
}

bool joyUp() {
  return joyDy() < -JOY_DEADZONE;
}

bool joyDown() {
  return joyDy() > JOY_DEADZONE;
}

bool joyLeft() {
  return joyDx() < -JOY_DEADZONE;
}

bool joyRight() {
  return joyDx() > JOY_DEADZONE;
}

void drawMenu() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  display.setCursor(34, 6);
  display.print("OLED GAMES");
  display.drawLine(8, 17, 119, 17, SSD1306_WHITE);

  if (menuIndex < menuTop) menuTop = menuIndex;
  if (menuIndex >= menuTop + 4) menuTop = menuIndex - 3;

  for (uint8_t row = 0; row < 4 && row + menuTop < MENU_COUNT; row++) {
    uint8_t i = row + menuTop;
    uint8_t y = 21 + row * 9;
    if (menuIndex == i) {
      display.fillRect(14, y - 2, 100, 10, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    }
    display.setCursor(22, y);
    display.print(i + 1);
    display.print(". ");
    display.print(MENU_ITEMS[i]);
    display.setTextColor(SSD1306_WHITE);
  }

  display.setCursor(15, 56);
  display.print("UP/DOWN  PRESS=OK");
  display.display();
}

void updateMenu() {
  if (millis() - lastMenuMoveMs > 180) {
    if (joyUp()) {
      if (menuIndex > 0) menuIndex--;
      lastMenuMoveMs = millis();
    } else if (joyDown()) {
      if (menuIndex < MENU_COUNT - 1) menuIndex++;
      lastMenuMoveMs = millis();
    }
  }
  if (clicked()) {
    if (menuIndex == 0) {
      resetSnake();
      mode = SNAKE;
    } else if (menuIndex == 1) {
      resetFlappy();
      mode = FLAPPY;
    } else if (menuIndex == 2) {
      resetCarDodge();
      mode = CAR_DODGE;
    } else {
      resetMiniGame(menuIndex - 3);
      mode = MINI_GAME;
    }
  }
}

// ---------------- Snake ----------------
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

void resetSnake() {
  snakeLength = 4;
  uint8_t sx = GRID_COLS / 2;
  uint8_t sy = GRID_ROWS / 2;
  for (uint8_t i = 0; i < snakeLength; i++) {
    snakeX[i] = sx - i;
    snakeY[i] = sy;
  }
  snakeDirX = 1;
  snakeDirY = 0;
  snakeGameOver = false;
  lastSnakeStepMs = millis();
  placeFood();
}

void updateSnakeInput() {
  if (millis() - lastSnakeInputMs < 80) return;
  lastSnakeInputMs = millis();

  if (clicked()) {
    if (snakeGameOver) resetSnake();
    else mode = MENU;
    return;
  }

  if (joyLeft() && snakeDirX != 1) {
    snakeDirX = -1;
    snakeDirY = 0;
  } else if (joyRight() && snakeDirX != -1) {
    snakeDirX = 1;
    snakeDirY = 0;
  } else if (joyUp() && snakeDirY != 1) {
    snakeDirX = 0;
    snakeDirY = -1;
  } else if (joyDown() && snakeDirY != -1) {
    snakeDirX = 0;
    snakeDirY = 1;
  }
}

void stepSnake() {
  if (snakeGameOver || millis() - lastSnakeStepMs < 160) return;
  lastSnakeStepMs = millis();

  int newX = snakeX[0] + snakeDirX;
  int newY = snakeY[0] + snakeDirY;

  if (newX < 0 || newX >= GRID_COLS || newY < 0 || newY >= GRID_ROWS) {
    snakeGameOver = true;
    return;
  }
  for (uint8_t i = 0; i < snakeLength; i++) {
    if (snakeX[i] == newX && snakeY[i] == newY) {
      snakeGameOver = true;
      return;
    }
  }

  bool ate = (newX == foodX && newY == foodY);
  if (ate && snakeLength < MAX_SNAKE) snakeLength++;

  for (int i = snakeLength - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }
  snakeX[0] = newX;
  snakeY[0] = newY;
  if (ate) placeFood();
}

void drawSnake() {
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
    if (i == 0) display.fillRect(px, py, CELL, CELL, SSD1306_WHITE);
    else display.drawRect(px, py, CELL, CELL, SSD1306_WHITE);
  }

  if (snakeGameOver) {
    display.fillRect(24, 24, 80, 24, SSD1306_BLACK);
    display.drawRect(24, 24, 80, 24, SSD1306_WHITE);
    display.setCursor(38, 29);
    display.print("GAME OVER");
    display.setCursor(31, 39);
    display.print("Click restart");
  }
  display.display();
}

// ---------------- Flappy ----------------
void resetFlappy() {
  birdY = 30;
  birdVelocity = 0;
  pipeX = 128;
  pipeGapY = random(18, 44);
  flappyScore = 0;
  flappyGameOver = false;
  lastFlappyStepMs = millis();
  lastFlapMs = 0;
}

void updateFlappyInput() {
  if (clicked()) {
    if (flappyGameOver) resetFlappy();
    else mode = MENU;
    return;
  }

  if (!flappyGameOver && joyUp() && millis() - lastFlapMs > 180) {
    birdVelocity = -2.9;
    lastFlapMs = millis();
  }
}

void stepFlappy() {
  if (flappyGameOver || millis() - lastFlappyStepMs < 35) return;
  lastFlappyStepMs = millis();

  birdVelocity += 0.22;
  birdY += birdVelocity;

  pipeX -= 2;
  if (pipeX < -12) {
    pipeX = 128;
    pipeGapY = random(18, 44);
    flappyScore++;
  }

  if (birdY < 10 || birdY > 61) {
    flappyGameOver = true;
  }

  int birdX = 24;
  int gapTop = pipeGapY - 10;
  int gapBottom = pipeGapY + 10;
  bool inPipeX = birdX + 3 >= pipeX && birdX <= pipeX + 10;
  bool hitPipe = inPipeX && (birdY < gapTop || birdY > gapBottom);
  if (hitPipe) flappyGameOver = true;
}

void drawFlappy() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("FLAPPY");
  display.setCursor(72, 0);
  display.print("Score:");
  display.print(flappyScore);
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  int gapTop = pipeGapY - 10;
  int gapBottom = pipeGapY + 10;
  display.fillRect(pipeX, 11, 10, max(0, gapTop - 11), SSD1306_WHITE);
  display.fillRect(pipeX, gapBottom, 10, 64 - gapBottom, SSD1306_WHITE);

  int birdX = 24;
  display.fillCircle(birdX, birdY, 3, SSD1306_WHITE);
  display.drawPixel(birdX + 1, birdY - 1, SSD1306_BLACK);

  display.setCursor(0, 56);
  display.print("UP=flap Click=menu");

  if (flappyGameOver) {
    display.fillRect(24, 24, 80, 24, SSD1306_BLACK);
    display.drawRect(24, 24, 80, 24, SSD1306_WHITE);
    display.setCursor(38, 29);
    display.print("GAME OVER");
    display.setCursor(31, 39);
    display.print("Click restart");
  }
  display.display();
}

// ---------------- Car Dodge ----------------
int laneX(uint8_t lane) {
  return ROAD_LEFT + 8 + lane * 22;
}

void resetCarDodge() {
  playerLane = 1;
  enemyLane = random(0, LANE_COUNT);
  enemyY = -CAR_H;
  carScore = 0;
  carGameOver = false;
  lastCarStepMs = millis();
  lastCarInputMs = 0;
}

void drawCar(int x, int y, bool filled) {
  if (filled) {
    display.fillRect(x, y, CAR_W, CAR_H, SSD1306_WHITE);
    display.drawPixel(x + 2, y + 1, SSD1306_BLACK);
    display.drawPixel(x + 7, y + 1, SSD1306_BLACK);
  } else {
    display.drawRect(x, y, CAR_W, CAR_H, SSD1306_WHITE);
    display.drawFastHLine(x + 2, y + 2, 6, SSD1306_WHITE);
  }
}

void updateCarInput() {
  if (clicked()) {
    if (carGameOver) resetCarDodge();
    else mode = MENU;
    return;
  }

  if (millis() - lastCarInputMs < 160 || carGameOver) return;
  if (joyLeft() && playerLane > 0) {
    playerLane--;
    lastCarInputMs = millis();
  } else if (joyRight() && playerLane < LANE_COUNT - 1) {
    playerLane++;
    lastCarInputMs = millis();
  }
}

void stepCarDodge() {
  if (carGameOver || millis() - lastCarStepMs < 55) return;
  lastCarStepMs = millis();

  uint8_t speed = 2 + min(static_cast<uint16_t>(carScore / 8), static_cast<uint16_t>(4));
  enemyY += speed;

  if (enemyY > 64) {
    enemyY = -CAR_H;
    enemyLane = random(0, LANE_COUNT);
    carScore++;
  }

  int playerY = 52;
  bool sameLane = enemyLane == playerLane;
  bool overlaps = enemyY + CAR_H >= playerY && enemyY <= playerY + CAR_H;
  if (sameLane && overlaps) {
    carGameOver = true;
  }
}

void drawCarDodge() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("CAR DODGE");
  display.setCursor(72, 0);
  display.print("Score:");
  display.print(carScore);
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.drawFastVLine(ROAD_LEFT, 11, 53, SSD1306_WHITE);
  display.drawFastVLine(ROAD_RIGHT, 11, 53, SSD1306_WHITE);
  for (uint8_t y = 14; y < 64; y += 10) {
    display.drawFastVLine(ROAD_LEFT + 24, y, 5, SSD1306_WHITE);
    display.drawFastVLine(ROAD_LEFT + 48, y, 5, SSD1306_WHITE);
  }

  drawCar(laneX(enemyLane), enemyY, false);
  drawCar(laneX(playerLane), 52, true);

  display.setCursor(0, 56);
  display.print("LEFT/RIGHT Click=menu");

  if (carGameOver) {
    display.fillRect(24, 24, 80, 24, SSD1306_BLACK);
    display.drawRect(24, 24, 80, 24, SSD1306_WHITE);
    display.setCursor(38, 29);
    display.print("CRASH!");
    display.setCursor(31, 39);
    display.print("Click restart");
  }
  display.display();
}

// ---------------- Extra mini games ----------------
void resetMiniGame(uint8_t kind) {
  miniKind = kind;
  miniPlayerX = 60;
  miniPlayerY = 54;
  miniObjX = random(20, 108);
  miniObjY = 18;
  miniObj2X = random(10, 118);
  miniObj2Y = 28;
  miniVX = random(0, 2) ? 2 : -2;
  miniVY = 2;
  miniScore = 0;
  miniGameOver = false;
  miniWaiting = false;
  miniLastStepMs = millis();
  miniStartMs = millis();
  mazeX = 0;
  mazeY = 0;

  if (miniKind == 7) {
    miniWaiting = true;
    miniStartMs = millis() + random(900, 2800);
  }
}

const char *miniTitle() {
  return MENU_ITEMS[miniKind + 3];
}

void drawMiniHeader() {
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(miniTitle());
  display.setCursor(82, 0);
  display.print("S:");
  display.print(miniScore);
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);
}

void updateMiniInput() {
  bool press = clicked();
  if (miniGameOver) {
    if (press) resetMiniGame(miniKind);
    return;
  }

  if (miniKind == 7) {
    if (press) {
      if (miniWaiting && millis() < miniStartMs) {
        miniGameOver = true;
      } else {
        miniScore++;
        miniWaiting = true;
        miniStartMs = millis() + random(800, 2500);
      }
    }
    return;
  }

  if (press) {
    mode = MENU;
    return;
  }

  if (miniKind == 0 || miniKind == 1 || miniKind == 3 || miniKind == 9) {
    if (joyLeft()) miniPlayerX -= 3;
    if (joyRight()) miniPlayerX += 3;
    miniPlayerX = constrain(miniPlayerX, 4, 116);
  } else if (miniKind == 2 || miniKind == 6 || miniKind == 8) {
    if (joyLeft()) miniPlayerX -= 3;
    if (joyRight()) miniPlayerX += 3;
    if (joyUp()) miniPlayerY -= 3;
    if (joyDown()) miniPlayerY += 3;
    miniPlayerX = constrain(miniPlayerX, 4, 120);
    miniPlayerY = constrain(miniPlayerY, 14, 58);
  } else if (miniKind == 4) {
    if (joyUp() && miniPlayerY >= 53) miniVY = -5;
  } else if (miniKind == 5) {
    static unsigned long lastMazeMove = 0;
    if (millis() - lastMazeMove > 140) {
      int nx = mazeX;
      int ny = mazeY;
      if (joyLeft()) nx--;
      if (joyRight()) nx++;
      if (joyUp()) ny--;
      if (joyDown()) ny++;
      if (nx >= 0 && nx < MAZE_W && ny >= 0 && ny < MAZE_H && MAZE_MAP[ny][nx] != '#') {
        mazeX = nx;
        mazeY = ny;
      }
      lastMazeMove = millis();
    }
  }
}

void stepMiniGame() {
  if (miniGameOver || millis() - miniLastStepMs < 35) return;
  miniLastStepMs = millis();

  if (miniKind == 0) { // Pong
    miniObjX += miniVX;
    miniObjY += miniVY;
    if (miniObjX <= 2 || miniObjX >= 124) miniVX = -miniVX;
    if (miniObjY <= 12) miniVY = abs(miniVY);
    if (miniObjY >= 52 && miniObjY <= 56 && miniObjX >= miniPlayerX && miniObjX <= miniPlayerX + 18) {
      miniVY = -abs(miniVY);
      miniScore++;
    }
    if (miniObjY > 63) miniGameOver = true;
  } else if (miniKind == 1) { // Breakout
    miniObjX += miniVX;
    miniObjY += miniVY;
    if (miniObjX <= 2 || miniObjX >= 124) miniVX = -miniVX;
    if (miniObjY <= 18) {
      miniVY = abs(miniVY);
      miniScore++;
    }
    if (miniObjY >= 52 && miniObjY <= 56 && miniObjX >= miniPlayerX && miniObjX <= miniPlayerX + 20) miniVY = -abs(miniVY);
    if (miniObjY > 63) miniGameOver = true;
  } else if (miniKind == 2) { // Space Dodge
    miniObjY += 3;
    if (miniObjY > 64) {
      miniObjY = 12;
      miniObjX = random(4, 120);
      miniScore++;
    }
    if (abs(miniObjX - miniPlayerX) < 6 && abs(miniObjY - miniPlayerY) < 6) miniGameOver = true;
  } else if (miniKind == 3) { // Catch
    miniObjY += 2;
    if (miniObjY > 60) {
      if (miniObjX >= miniPlayerX && miniObjX <= miniPlayerX + 18) miniScore++;
      else miniGameOver = true;
      miniObjY = 12;
      miniObjX = random(5, 120);
    }
  } else if (miniKind == 4) { // Runner
    miniVY += 1;
    miniPlayerY += miniVY;
    if (miniPlayerY > 54) {
      miniPlayerY = 54;
      miniVY = 0;
    }
    miniObjX -= 3;
    if (miniObjX < -8) {
      miniObjX = 128;
      miniScore++;
    }
    if (miniObjX < 24 && miniObjX > 12 && miniPlayerY > 48) miniGameOver = true;
  } else if (miniKind == 5) { // Maze
    if (mazeX == MAZE_W - 1 && mazeY == MAZE_H - 1) {
      miniScore++;
      mazeX = 0;
      mazeY = 0;
    }
  } else if (miniKind == 6) { // Shooter
    miniObjY += 2;
    if (miniObjY > 64) {
      miniObjY = 12;
      miniObjX = random(8, 120);
    }
    if (abs(miniObjX - miniPlayerX) < 7 && abs(miniObjY - miniPlayerY) < 7) miniGameOver = true;
    if (joyUp() && abs(miniObjX - miniPlayerX) < 5 && miniObjY < miniPlayerY) {
      miniScore++;
      miniObjY = 12;
      miniObjX = random(8, 120);
    }
  } else if (miniKind == 7) { // Reaction
    if (!miniWaiting) miniWaiting = true;
  } else if (miniKind == 8) { // Target
    if (abs(miniObjX - miniPlayerX) < 5 && abs(miniObjY - miniPlayerY) < 5) {
      miniScore++;
      miniObjX = random(8, 120);
      miniObjY = random(16, 56);
    }
  } else if (miniKind == 9) { // Race
    miniObjY += 3;
    miniObj2Y += 2;
    if (miniObjY > 64) {
      miniObjY = 12;
      miniObjX = random(30, 92);
      miniScore++;
    }
    if (miniObj2Y > 64) {
      miniObj2Y = 12;
      miniObj2X = random(30, 92);
      miniScore++;
    }
    if ((abs(miniObjX - miniPlayerX) < 8 && abs(miniObjY - 54) < 8) ||
        (abs(miniObj2X - miniPlayerX) < 8 && abs(miniObj2Y - 54) < 8)) miniGameOver = true;
  }
}

void drawMiniGame() {
  display.clearDisplay();
  drawMiniHeader();

  if (miniKind == 0) {
    display.fillRect(miniPlayerX, 56, 18, 3, SSD1306_WHITE);
    display.fillCircle(miniObjX, miniObjY, 2, SSD1306_WHITE);
  } else if (miniKind == 1) {
    for (uint8_t i = 0; i < 8; i++) display.drawRect(i * 16 + 1, 13, 14, 5, SSD1306_WHITE);
    display.fillRect(miniPlayerX, 56, 20, 3, SSD1306_WHITE);
    display.fillCircle(miniObjX, miniObjY, 2, SSD1306_WHITE);
  } else if (miniKind == 2) {
    display.fillTriangle(miniPlayerX, miniPlayerY - 4, miniPlayerX - 4, miniPlayerY + 4, miniPlayerX + 4, miniPlayerY + 4, SSD1306_WHITE);
    display.fillRect(miniObjX - 3, miniObjY - 3, 6, 6, SSD1306_WHITE);
  } else if (miniKind == 3) {
    display.fillCircle(miniObjX, miniObjY, 3, SSD1306_WHITE);
    display.drawRect(miniPlayerX, 56, 18, 5, SSD1306_WHITE);
  } else if (miniKind == 4) {
    display.drawLine(0, 61, 127, 61, SSD1306_WHITE);
    display.fillRect(16, miniPlayerY, 7, 7, SSD1306_WHITE);
    display.fillRect(miniObjX, 53, 7, 8, SSD1306_WHITE);
  } else if (miniKind == 5) {
    const uint8_t cellW = 11;
    const uint8_t cellH = 7;
    const uint8_t ox = 9;
    const uint8_t oy = 15;
    display.drawRect(ox - 1, oy - 1, MAZE_W * cellW + 2, MAZE_H * cellH + 2, SSD1306_WHITE);
    for (uint8_t y = 0; y < MAZE_H; y++) {
      for (uint8_t x = 0; x < MAZE_W; x++) {
        if (MAZE_MAP[y][x] == '#') {
          display.fillRect(ox + x * cellW, oy + y * cellH, cellW, cellH, SSD1306_WHITE);
        }
      }
    }
    display.drawRect(ox + (MAZE_W - 1) * cellW + 2, oy + (MAZE_H - 1) * cellH + 1, 7, 5, SSD1306_WHITE);
    display.fillRect(ox + mazeX * cellW + 3, oy + mazeY * cellH + 2, 5, 4, SSD1306_WHITE);
  } else if (miniKind == 6) {
    display.fillTriangle(miniPlayerX, miniPlayerY - 5, miniPlayerX - 5, miniPlayerY + 5, miniPlayerX + 5, miniPlayerY + 5, SSD1306_WHITE);
    display.drawLine(miniPlayerX, miniPlayerY - 8, miniPlayerX, 12, SSD1306_WHITE);
    display.drawRect(miniObjX - 4, miniObjY - 4, 8, 8, SSD1306_WHITE);
  } else if (miniKind == 7) {
    display.setCursor(36, 28);
    if (millis() >= miniStartMs) display.print("PRESS NOW!");
    else display.print("WAIT...");
  } else if (miniKind == 8) {
    display.drawCircle(miniObjX, miniObjY, 5, SSD1306_WHITE);
    display.drawFastHLine(miniPlayerX - 4, miniPlayerY, 9, SSD1306_WHITE);
    display.drawFastVLine(miniPlayerX, miniPlayerY - 4, 9, SSD1306_WHITE);
  } else if (miniKind == 9) {
    display.drawFastVLine(28, 11, 53, SSD1306_WHITE);
    display.drawFastVLine(100, 11, 53, SSD1306_WHITE);
    display.drawRect(miniPlayerX, 54, 10, 8, SSD1306_WHITE);
    display.fillRect(miniObjX, miniObjY, 10, 8, SSD1306_WHITE);
    display.fillRect(miniObj2X, miniObj2Y, 10, 8, SSD1306_WHITE);
  }

  display.setCursor(0, 56);
  display.print(miniKind == 7 ? "Press on GO" : "Press=menu");
  if (miniGameOver) {
    display.fillRect(24, 24, 80, 24, SSD1306_BLACK);
    display.drawRect(24, 24, 80, 24, SSD1306_WHITE);
    display.setCursor(38, 29);
    display.print("GAME OVER");
    display.setCursor(31, 39);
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
  drawMenu();
}

void loop() {
  if (mode == MENU) {
    updateMenu();
    drawMenu();
  } else if (mode == SNAKE) {
    updateSnakeInput();
    stepSnake();
    drawSnake();
  } else if (mode == FLAPPY) {
    updateFlappyInput();
    stepFlappy();
    drawFlappy();
  } else if (mode == CAR_DODGE) {
    updateCarInput();
    stepCarDodge();
    drawCarDodge();
  } else if (mode == MINI_GAME) {
    updateMiniInput();
    stepMiniGame();
    drawMiniGame();
  }
  delay(25);
}
