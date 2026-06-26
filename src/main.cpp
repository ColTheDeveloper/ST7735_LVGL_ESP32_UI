#include <Arduino.h>
#include <SPI.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define TFT_CS    10
#define TFT_DC     9
#define TFT_RST    8
#define TFT_MOSI  11
#define TFT_SCLK  12

#define BTN_PIN    18   // BOOT button on ESP32-S3 DevKit

#define SCREEN_W 128
#define SCREEN_H 160
#define HUD_H     14   // score bar — obstacles start below this

// RGB565 colors not in ST77XX_* palette
#define COLOR_PANEL     0x000F  // navy blue
#define COLOR_PIPE_CAP  0x0320  // dark green
#define COLOR_SKY       0x0410  // deep blue
#define COLOR_GROUND    0x4208  // earth brown

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
Preferences prefs;

// --- game state ---
enum GameState { PLAYING, GAME_OVER };

GameState state = PLAYING;
int score = 0;
int bestScore = 0;

// player
float playerY = SCREEN_H / 2.0f;
float playerVel = 0;
const float GRAVITY = 0.45f;
const float FLAP_VEL = -5.5f;
const int PLAYER_X = 22;
const int PLAYER_R = 6;

// obstacles
const int MAX_OBS = 2;
const int OBS_W = 14;  //14
const int GAP_H = 80;  //42
const int OBS_SPEED = 2;

struct Obstacle {
  int x;
  int gapY;  // center of gap
  bool scored;
};

Obstacle obstacles[MAX_OBS];
int obsSpacing;

// timing
uint32_t lastFrame = 0;
const uint32_t FRAME_MS = 32;  //33

// button
bool btnPrev = true;
uint32_t btnDownMs = 0;

void resetObstacle(Obstacle &o, int startX) {
  o.x = startX;
  o.gapY = random(HUD_H + GAP_H / 2 + 4, SCREEN_H - GAP_H / 2 - 4);
  o.scored = false;
}

void initObstacles() {
  obsSpacing = SCREEN_W / MAX_OBS + OBS_W;
  for (int i = 0; i < MAX_OBS; i++) {
    resetObstacle(obstacles[i], SCREEN_W + i * obsSpacing);
  }
}

void resetGame() {
  state = PLAYING;
  score = 0;
  playerY = SCREEN_H / 2.0f;
  playerVel = 0;
  initObstacles();
}

void loadBestScore() {
  prefs.begin("flappy", true);
  bestScore = prefs.getInt("best", 0);
  prefs.end();
}

void saveBestScore() {
  prefs.begin("flappy", false);
  prefs.putInt("best", bestScore);
  prefs.end();
}

void updateBestScore() {
  if (score > bestScore) {
    bestScore = score;
    saveBestScore();
  }
}

bool buttonPressed() {
  bool down = digitalRead(BTN_PIN) == LOW;
  bool pressed = btnPrev && !down;
  btnPrev = down;
  return pressed;
}

bool buttonHeld() {
  return digitalRead(BTN_PIN) == LOW;
}

void drawBirdAt(int x, int y) {
  tft.fillCircle(x, y, PLAYER_R, ST77XX_YELLOW);
  tft.fillCircle(x + 3, y - 2, 2, ST77XX_BLACK);
  tft.fillRect(x - 8, y - 2, 6, 4, ST77XX_ORANGE);
}

void drawPlayer() {
  drawBirdAt(PLAYER_X, (int)playerY);
}

void erasePlayer(int py) {
  tft.fillRect(PLAYER_X - 10, py - PLAYER_R - 1, 20, PLAYER_R * 2 + 2, ST77XX_BLACK);
}

void drawObstacle(const Obstacle &o) {
  int gapTop = o.gapY - GAP_H / 2;
  int gapBot = o.gapY + GAP_H / 2;
  tft.fillRect(o.x, HUD_H, OBS_W, gapTop - HUD_H, ST77XX_GREEN);
  tft.fillRect(o.x, gapBot, OBS_W, SCREEN_H - gapBot, ST77XX_GREEN);
  // pipe caps
  tft.fillRect(o.x - 2, gapTop - 4, OBS_W + 4, 4, COLOR_PIPE_CAP);
  tft.fillRect(o.x - 2, gapBot, OBS_W + 4, 4, COLOR_PIPE_CAP);
}

void eraseObstacle(const Obstacle &o) {
  tft.fillRect(o.x - 3, HUD_H, OBS_W + 6, SCREEN_H - HUD_H, ST77XX_BLACK);
}

void drawTitlePipe(int x, int gapY) {
  int gapTop = gapY - 18;
  int gapBot = gapY + 18;
  tft.fillRect(x, 40, 12, gapTop - 40, ST77XX_GREEN);
  tft.fillRect(x, gapBot, 12, SCREEN_H - 24 - gapBot, ST77XX_GREEN);
  tft.fillRect(x - 2, gapTop - 3, 16, 3, COLOR_PIPE_CAP);
  tft.fillRect(x - 2, gapBot, 16, 3, COLOR_PIPE_CAP);
}

void drawTitleScreen(uint32_t t) {
  tft.fillScreen(COLOR_SKY);

  // header band
  tft.fillRect(0, 0, SCREEN_W, 38, COLOR_PANEL);
  tft.drawFastHLine(0, 38, SCREEN_W, ST77XX_CYAN);
  tft.drawFastHLine(0, 39, SCREEN_W, ST77XX_CYAN);

  tft.setTextSize(2);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(10, 6);
  tft.print("FLAPPY");

  // tft.setTextColor(ST77XX_CYAN);
  // tft.setCursor(34, 28);
  // tft.print("one button");
  
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(90, 6);
  tft.print("BEST");
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(95, 18);
  tft.print(bestScore);

  // preview scene
  drawTitlePipe(88, 78);
  drawTitlePipe(108, 58);

  int bob = ((t / 140) % 10) - 5;
  drawBirdAt(46, 72 + bob);

  // ground
  tft.fillRect(0, SCREEN_H - 22, SCREEN_W, 22, COLOR_GROUND);
  tft.drawFastHLine(0, SCREEN_H - 22, SCREEN_W, ST77XX_GREEN);

  // instructions
//   tft.setTextSize(1);
//   tft.setTextColor(ST77XX_WHITE);
//   tft.setCursor(14, 108);
//   tft.print("Flap through the gaps");

  // blinking start button
  bool highlight = (t / 450) % 2 == 0;
  int btnY = 124;
  if (highlight) {
    tft.fillRoundRect(10, btnY, SCREEN_W - 20, 24, 5, ST77XX_YELLOW);
    tft.setTextColor(ST77XX_BLACK);
  } else {
    tft.fillRoundRect(10, btnY, SCREEN_W - 20, 24, 5, COLOR_PANEL);
    tft.drawRoundRect(10, btnY, SCREEN_W - 20, 24, 5, ST77XX_YELLOW);
    tft.setTextColor(ST77XX_YELLOW);
  }
  tft.setCursor(24, btnY + 8);
  tft.print("PRESS TO START");
}

void showTitleScreen() {
  uint32_t t = 0;
  while (!buttonPressed()) {
    drawTitleScreen(t);
    delay(30);
    t += 30;
  }
  delay(200);
  while (buttonHeld()) delay(10);
}

void drawHUD() {
  tft.fillRect(0, 0, SCREEN_W, HUD_H, COLOR_PANEL);
  tft.drawFastHLine(0, HUD_H - 1, SCREEN_W, ST77XX_CYAN);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(4, 3);
  tft.print("SCORE: ");
  tft.print(score);
}

void drawGameOver() {
  tft.fillRect(10, 55, SCREEN_W - 20, 50, COLOR_PANEL);
  tft.drawRect(10, 55, SCREEN_W - 20, 50, ST77XX_WHITE);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(28, 62);
  tft.print("GAME OVER");
  tft.setCursor(22, 76);
  tft.print("Score: ");
  tft.print(score);
  tft.setCursor(22, 88);
  tft.print("Best:  ");
  tft.print(bestScore);
  tft.setCursor(20, 110);
  tft.setTextColor(ST77XX_YELLOW);
  tft.print("Press to retry");
}

void updatePlaying() {
  if (buttonPressed()) {
    playerVel = FLAP_VEL;
  }

  int oldY = (int)playerY;
  playerVel += GRAVITY;
  playerY += playerVel;

  if (playerY - PLAYER_R < HUD_H + 2) {
    playerY = HUD_H + 2 + PLAYER_R;
    playerVel = 0;
  }
  if (playerY + PLAYER_R > SCREEN_H) {
    state = GAME_OVER;
    updateBestScore();
    return;
  }

  for (int i = 0; i < MAX_OBS; i++) {
    Obstacle &o = obstacles[i];
    int oldX = o.x;
    o.x -= OBS_SPEED;

    if (!o.scored && o.x + OBS_W < PLAYER_X) {
      o.scored = true;
      score++;
    }

    if (o.x + OBS_W < 0) {
      eraseObstacle(o);
      int maxX = o.x;
      for (int j = 0; j < MAX_OBS; j++) {
        if (obstacles[j].x > maxX) maxX = obstacles[j].x;
      }
      resetObstacle(o, maxX + obsSpacing);
    } else if (oldX != o.x) {
      eraseObstacle({oldX, o.gapY, o.scored});
      drawObstacle(o);
    }

    // collision
    int gapTop = o.gapY - GAP_H / 2;
    int gapBot = o.gapY + GAP_H / 2;
    bool inX = PLAYER_X + PLAYER_R > o.x && PLAYER_X - PLAYER_R < o.x + OBS_W;
    bool inGap = playerY - PLAYER_R > gapTop && playerY + PLAYER_R < gapBot;
    if (inX && !inGap) {
      state = GAME_OVER;
      updateBestScore();
      return;
    }
  }

  if (oldY != (int)playerY) {
    erasePlayer(oldY);
    drawPlayer();
  }

  static int lastScore = -1;
  if (score != lastScore) {
    drawHUD();
    lastScore = score;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  randomSeed(esp_random());
  loadBestScore();

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  SPI.setFrequency(20000000);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);

  showTitleScreen();

  resetGame();
  tft.fillScreen(ST77XX_BLACK);
  drawHUD();
  for (int i = 0; i < MAX_OBS; i++) {
    drawObstacle(obstacles[i]);
  }
  drawPlayer();
  lastFrame = millis();
}

void loop() {
  uint32_t now = millis();
  if (now - lastFrame < FRAME_MS) return;
  lastFrame = now;

//   drawPlayer();

  if (state == PLAYING) {
    updatePlaying();
    if (state == GAME_OVER) {
      drawGameOver();
    }
  } else {
    if (buttonPressed()) {
      tft.fillScreen(ST77XX_BLACK);
      resetGame();
      drawHUD();
      for (int i = 0; i < MAX_OBS; i++) {
        drawObstacle(obstacles[i]);
      }
      drawPlayer();
    }
  }
}
