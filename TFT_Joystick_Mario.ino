/*
Mario Game Replication

Wire Connection
1. ST7735 TFT Display (SPI) Wiring
ST7735 Pin	Arduino Pin	Notes
VCC	5V	Power
GND	GND	Ground
SCL / SCK	13	SPI Clock
SDA / MOSI	11	SPI Data (Master Out)
RES / RST	9	Reset pin (custom assigned)
DC	8	Data/Command pin
CS	10	Chip Select
BL	5V (or PWM)	Backlight (optional)

2. Joystick Module Wiring
Joystick Pin	Arduino Pin	Notes
VCC	5V	Power
GND	GND	Ground
VRx	A0	X-axis analog
VRy	A1	Y-axis analog
SW	(optional)	Button press (not used in your current code)

*/

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

// TFT Pins
#define TFT_CS     10
#define TFT_RST    9
#define TFT_DC     8

// Joystick Pins
#define JOY_X A0
#define JOY_Y A1

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// Game Constants
#define GROUND_Y 108
#define MARIO_W  8
#define MARIO_H  8
#define ENEMY_W  8
#define ENEMY_H  8
#define BLOCK_W  16
#define BLOCK_H  16
#define GRAVITY  1
#define JUMP_STRENGTH -10
#define MAX_RESTARTS 10

// Mario Variables
int marioX = 40, marioY = GROUND_Y - MARIO_H;
int velocityY = 0;
bool isJumping = false;

// Background Variables
int blockX[10], blockY[10];  // Blocks position
int blockSpeed = 1; // Speed of blocks
int bgX = 0;  // Background scrolling position

// Score
unsigned long score = 0;
unsigned long lastScoreUpdate = 0;

bool gameOver = false;
int restartCount = 0;
bool gameOverForever = false;

void drawMario(int x, int y, uint16_t color) {
  tft.fillRect(x, y, MARIO_W, MARIO_H, color);
}

void drawBlock(int x, int y, uint16_t color) {
  tft.fillRect(x, y, BLOCK_W, BLOCK_H, color);
}

void drawGround() {
  tft.fillRect(0, GROUND_Y, 160, 20, ST77XX_GREEN);
}

void resetGame() {
  marioX = 40;
  marioY = GROUND_Y - MARIO_H;
  velocityY = 0;
  isJumping = false;

  // Reset blocks
  for (int i = 0; i < 10; i++) {
    blockX[i] = 160 + i * 40;
    blockY[i] = GROUND_Y - BLOCK_H;
  }

  score = 0;
  lastScoreUpdate = millis();
  gameOver = false;

  tft.fillScreen(ST77XX_CYAN);
  drawGround();
}

void showFinalGameOver() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_RED);
  tft.setTextSize(2);
  tft.setCursor(20, 40);
  tft.print("GAME OVER");

  tft.setTextSize(1);
  tft.setCursor(20, 70);
  tft.setTextColor(ST77XX_WHITE);
  tft.print("Final Score: ");
  tft.print(score);
}

void showGameOverAndRestart() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_RED);
  tft.setTextSize(2);
  tft.setCursor(20, 40);
  tft.print("Ouch!");

  tft.setTextSize(1);
  tft.setCursor(30, 70);
  tft.setTextColor(ST77XX_WHITE);
  tft.print("Score: ");
  tft.print(score);

  delay(2000);
  restartCount++;

  if (restartCount >= MAX_RESTARTS) {
    gameOverForever = true;
    showFinalGameOver();
  } else {
    resetGame();
  }
}

void setup() {
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.fillScreen(ST77XX_CYAN);
  drawGround();
  drawMario(marioX, marioY, ST77XX_RED);
  for (int i = 0; i < 10; i++) {
    blockX[i] = 160 + i * 40;
    blockY[i] = GROUND_Y - BLOCK_H;
    drawBlock(blockX[i], blockY[i], ST77XX_BLUE);
  }
}

void loop() {
  if (gameOverForever) return;

  if (gameOver) {
    showGameOverAndRestart();
    return;
  }

  // Erase previous
  drawMario(marioX, marioY, ST77XX_CYAN);
  for (int i = 0; i < 10; i++) {
    drawBlock(blockX[i], blockY[i], ST77XX_CYAN);
  }

  // Joystick controls
  int xVal = analogRead(JOY_X);
  int yVal = analogRead(JOY_Y);

  if (xVal < 300 && marioX > 0) marioX -= 2;
  if (xVal > 700 && marioX < tft.width() - MARIO_W) marioX += 2;

  if (yVal < 300 && !isJumping) {
    velocityY = JUMP_STRENGTH;
    isJumping = true;
  }

  // Gravity
  marioY += velocityY;
  velocityY += GRAVITY;

  if (marioY >= GROUND_Y - MARIO_H) {
    marioY = GROUND_Y - MARIO_H;
    velocityY = 0;
    isJumping = false;
  }

  // Move background blocks (scroll effect)
  bgX -= blockSpeed;
  if (bgX <= -160) {
    bgX = 0;
  }

  // Move blocks to the left
  for (int i = 0; i < 10; i++) {
    blockX[i] -= blockSpeed;
    if (blockX[i] < 0) {
      blockX[i] = 160 + 40 * (9); // reset block position
    }
    drawBlock(blockX[i], blockY[i], ST77XX_BLUE);
  }

  // Collision detection
  for (int i = 0; i < 10; i++) {
    if (marioX < blockX[i] + BLOCK_W && marioX + MARIO_W > blockX[i] &&
        marioY < blockY[i] + BLOCK_H && marioY + MARIO_H > blockY[i]) {
      gameOver = true;
      return;
    }
  }

  // Score
  if (millis() - lastScoreUpdate >= 500) {
    score++;
    lastScoreUpdate = millis();
  }

  drawGround();
  drawMario(marioX, marioY, ST77XX_RED);

  tft.fillRect(0, 0, 60, 10, ST77XX_CYAN);
  tft.setTextColor(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setCursor(0, 0);
  tft.print("Score: ");
  tft.print(score);

  delay(30);  // Game speed
}
