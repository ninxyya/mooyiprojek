#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <soc/soc_caps.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ChronosESP32.h>
#include "MochiFace.h"


#define OLED_W       128
#define OLED_H       64
#define OLED_ADDR    0x3C
#define I2C_SDA      20
#define I2C_SCL      21


#define BTN_POKE_PIN   -1
#define BTN_MODE_PIN   -1


#define TOUCH_USE_DIGITAL         1
#define TOUCH_DIGITAL_ACTIVE_HIGH 1
#define TOUCH_PIN        1
#define TOUCH_THRESHOLD  30


#define BUZZER_PIN       3
#define BUZZER_FREQ_HZ   2000


Adafruit_SSD1306 display(OLED_W, OLED_H, &Wire, -1);
MochiFace face(&display);

ChronosESP32 watch("M.O.C.A");


enum RobotMode { MODE_FACE, MODE_MENU, MODE_CLOCK, MODE_GAMES, MODE_GAME_FLAPPY, MODE_GAME_DINO, MODE_NAV, MODE_NOTIF, MODE_CAMERA, MODE_ALARM_SET, MODE_ALARM_WAIT, MODE_STOPWATCH, MODE_FOCUS_SET, MODE_FOCUS_RUN, MODE_RING, MODE_FIND_PHONE, MODE_FIND_PHONE_FAIL, MODE_DICE, MODE_FOOD };
RobotMode currentMode = MODE_FACE;


#define IDLE_HOLD_MIN_MS  900
#define IDLE_HOLD_MAX_MS  2600
#define IDLE_FPS          12

static const char* FACE_IDLE_SEQUENCE[] = {
  "default", "squint", "default", "look_left", "look_right",
  "smile", "default", "squint", "smirk", "sleepy"
};
static const uint8_t FACE_IDLE_SEQUENCE_LEN = sizeof(FACE_IDLE_SEQUENCE) / sizeof(FACE_IDLE_SEQUENCE[0]);
uint8_t faceIdleIndex = 0;
uint32_t holdUntil = 0;
bool holding = false;

void nextEmoji() {
  if (FACE_IDLE_SEQUENCE_LEN == 0) return;
  const char* name = FACE_IDLE_SEQUENCE[faceIdleIndex++ % FACE_IDLE_SEQUENCE_LEN];
  face.play(name, false, IDLE_FPS);
  holding = false;
}

void moodUpdate() {
  if (currentMode != MODE_FACE) return;
  face.update();

  if (holding) {
    if ((int32_t)(millis() - holdUntil) >= 0) {
      nextEmoji();
    }
    return;
  }

  if (face.justFinished()) {
    holding = true;
    holdUntil = millis() + random(IDLE_HOLD_MIN_MS, IDLE_HOLD_MAX_MS);
    return;
  }

  if (!face.isPlaying()) {
    nextEmoji();
  }
}


void reactWith(const char* animName, bool loop = false, uint8_t fps = 15) {
  if (currentMode != MODE_FACE) return;
  face.play(animName, loop, fps);
  holding = false;
}


static const char* MENU_ITEMS[] = {
  "Games",
  "Alarm",
  "Watch",
  "Fokus",
  "Cari HP",
  "Dadu",
  "Food",
};
static const uint8_t MENU_ITEMS_LEN = sizeof(MENU_ITEMS) / sizeof(MENU_ITEMS[0]);

void clockEnter();


static const uint8_t MENU_TOTAL_LEN = MENU_ITEMS_LEN + 1;
uint8_t menuCursor = 0;


#define MENU_SLIDE_MS      220
#define MENU_FRAME_MS       24
#define MENU_ITEM_SPACING   43

uint8_t menuSlideFrom = 0;
uint8_t menuSlideTo = 0;
uint32_t menuSlideAt = 0;
uint32_t menuFrameAt = 0;
bool menuSliding = false;

void drawBatteryIcon(int16_t x, int16_t y, uint8_t pct, uint16_t color);


void drawMenuIcon(uint8_t index, int16_t x, int16_t y, uint16_t color) {
  switch (index) {
    case 0:
      display.fillRect(x, y + 3, 6, 4, color);
      display.drawFastVLine(x + 2, y, 4, color);
      display.fillCircle(x + 2, y, 1, color);
      break;
    case 1:
      display.drawCircle(x + 3, y + 4, 3, color);
      display.drawLine(x + 3, y + 4, x + 3, y + 2, color);
      display.drawLine(x + 3, y + 4, x + 5, y + 4, color);
      break;
    case 2:
      display.drawCircle(x + 3, y + 4, 3, color);
      display.drawFastVLine(x + 3, y, 1, color);
      break;
    case 3:
      display.drawCircle(x + 3, y + 3, 3, color);
      display.drawPixel(x + 3, y + 3, color);
      break;
    case 4:
      display.drawRoundRect(x + 1, y, 3, 7, 1, color);
      display.drawCircle(x + 6, y + 3, 2, color);
      break;
    case 5:
      display.drawRoundRect(x, y, 7, 7, 2, color);
      display.drawPixel(x + 3, y + 3, color);
      break;
    case 6:
      display.drawFastVLine(x + 1, y, 5, color);
      display.drawFastVLine(x + 3, y, 5, color);
      display.drawFastVLine(x + 5, y, 5, color);
      display.drawFastVLine(x + 3, y + 5, 2, color);
      break;
    default:
      display.drawRect(x, y + 1, 4, 6, color);
      display.drawLine(x + 4, y + 4, x + 7, y + 4, color);
      display.drawLine(x + 5, y + 2, x + 7, y + 4, color);
      display.drawLine(x + 5, y + 6, x + 7, y + 4, color);
      break;
  }
}

void drawMenuIconLarge(uint8_t index, int16_t x, int16_t y, uint16_t color) {
  switch (index) {
    case 0:
      display.fillRoundRect(x, y + 7, 13, 8, 2, color);
      display.drawFastVLine(x + 5, y, 8, color);
      display.fillCircle(x + 5, y, 2, color);
      display.drawPixel(x + 3, y + 10, SSD1306_BLACK);
      display.drawPixel(x + 10, y + 10, SSD1306_BLACK);
      break;
    case 1:
      display.drawCircle(x + 7, y + 8, 7, color);
      display.drawLine(x + 7, y + 8, x + 7, y + 3, color);
      display.drawLine(x + 7, y + 8, x + 12, y + 8, color);
      display.drawFastHLine(x + 3, y + 1, 3, color);
      display.drawFastHLine(x + 9, y + 1, 3, color);
      break;
    case 2:
      display.drawCircle(x + 7, y + 9, 6, color);
      display.drawFastHLine(x + 5, y + 1, 5, color);
      display.drawFastVLine(x + 7, y + 2, 3, color);
      display.drawLine(x + 7, y + 9, x + 10, y + 6, color);
      break;
    case 3:
      display.drawCircle(x + 7, y + 7, 7, color);
      display.drawCircle(x + 7, y + 7, 4, color);
      display.fillCircle(x + 7, y + 7, 1, color);
      break;
    case 4:
      display.drawRoundRect(x + 3, y, 7, 15, 2, color);
      display.drawCircle(x + 13, y + 7, 4, color);
      display.drawPixel(x + 6, y + 12, color);
      break;
    case 5:
      display.drawRoundRect(x, y, 15, 15, 3, color);
      display.fillCircle(x + 4, y + 4, 1, color);
      display.fillCircle(x + 11, y + 11, 1, color);
      break;
    case 6:
      display.drawFastVLine(x + 2, y, 10, color);
      display.drawFastVLine(x + 5, y, 10, color);
      display.drawFastVLine(x + 8, y, 10, color);
      display.drawFastVLine(x + 5, y + 10, 5, color);
      display.drawLine(x + 12, y, x + 14, y + 15, color);
      break;
    default:
      display.drawRect(x + 1, y + 2, 8, 12, color);
      display.drawLine(x + 8, y + 8, x + 15, y + 8, color);
      display.drawLine(x + 12, y + 5, x + 15, y + 8, color);
      display.drawLine(x + 12, y + 11, x + 15, y + 8, color);
      break;
  }
}

uint8_t menuWrapIndex(int16_t index) {
  while (index < 0) index += MENU_TOTAL_LEN;
  return index % MENU_TOTAL_LEN;
}

const char* menuLabel(uint8_t index) {
  return (index < MENU_ITEMS_LEN) ? MENU_ITEMS[index] : "Exit";
}

void drawMenuCarouselItem(uint8_t index, int16_t centerX, int16_t centerY, uint8_t focus) {
  if (centerX < -24 || centerX > OLED_W + 24) return;

  int16_t w = 28 + ((int16_t)focus * 16 / 255);
  int16_t h = 18 + ((int16_t)focus * 10 / 255);
  int16_t x = centerX - w / 2;
  int16_t y = centerY - h / 2;
  uint8_t r = 4 + ((uint16_t)focus * 2 / 255);
  bool active = focus > 180;

  display.drawRoundRect(x, y, w, h, r, SSD1306_WHITE);
  if (active) {
    display.drawRoundRect(x + 2, y + 2, w - 4, h - 4, r > 2 ? r - 2 : 1, SSD1306_WHITE);
    drawMenuIconLarge(index, centerX - 8, y + 6, SSD1306_WHITE);
  } else {
    drawMenuIcon(index, centerX - 4, y + 5, SSD1306_WHITE);
  }

  const char* label = menuLabel(index);
  uint8_t textW = strlen(label) * 6;
  int16_t tx = centerX - textW / 2;
  if (tx < 0) tx = 0;
  if (tx + textW > OLED_W) tx = OLED_W - textW;
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(tx, active ? 51 : 48);
  display.print(label);
}

void renderMenuCarousel(uint8_t baseIndex, uint8_t progress) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(OLED_W - 32, 1);
  display.print(F("Fitur"));

  if (watch.isConnected()) {
    drawBatteryIcon(2, 2, watch.getPhoneBattery(), SSD1306_WHITE);
  }

  display.drawFastHLine(0, 10, OLED_W, SSD1306_WHITE);

  for (int8_t rel = -2; rel <= 2; rel++) {
    int16_t shifted = ((int16_t)rel * 255) - progress;
    int16_t x = 64 + shifted * MENU_ITEM_SPACING / 255;
    uint16_t dist = abs(shifted);
    uint8_t focus = (dist >= 255) ? 0 : 255 - dist;
    drawMenuCarouselItem(menuWrapIndex((int16_t)baseIndex + rel), x, 33, focus);
  }

  const int16_t dotY = OLED_H - 3;
  const int16_t pitch = 6;
  const int16_t spanW = (MENU_TOTAL_LEN - 1) * pitch;
  int16_t dotX = (OLED_W - spanW) / 2;
  uint8_t activeIndex = menuSliding ? menuSlideTo : menuCursor;
  for (uint8_t i = 0; i < MENU_TOTAL_LEN; i++) {
    if (i == activeIndex) display.fillRoundRect(dotX - 2, dotY - 1, 5, 3, 1, SSD1306_WHITE);
    else                  display.drawPixel(dotX, dotY, SSD1306_WHITE);
    dotX += pitch;
  }

  display.display();
}


void drawFeatureHeader(uint8_t iconIndex, const char* label) {
  display.setTextSize(1);


  uint8_t textW = strlen(label) * 6;
  int16_t chipW = 6 + 7 + 3 + textW + 5;
  const int16_t chipH = 10;
  display.fillRoundRect(0, 0, chipW, chipH, 5, SSD1306_WHITE);
  drawMenuIcon(iconIndex, 4, 1, SSD1306_BLACK);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(14, 1);
  display.print(label);

  display.setTextColor(SSD1306_WHITE);
  display.drawFastHLine(0, 13, OLED_W, SSD1306_WHITE);
}


void drawBatteryIcon(int16_t x, int16_t y, uint8_t pct, uint16_t color) {
  display.drawRect(x, y, 9, 5, color);
  display.fillRect(x + 9, y + 1, 1, 3, color);
  uint8_t fillW = (uint8_t)((uint16_t)pct * 7 / 100);
  if (fillW > 7) fillW = 7;
  if (fillW > 0) display.fillRect(x + 1, y + 1, fillW, 3, color);
}

void renderMenu() {
  renderMenuCarousel(menuCursor, 0);
}


void menuAnimUpdate() {
  uint32_t now = millis();
  if (!menuSliding) return;
  if (now - menuFrameAt < MENU_FRAME_MS) return;
  menuFrameAt = now;

  uint32_t elapsed = now - menuSlideAt;
  if (elapsed >= MENU_SLIDE_MS) {
    menuSliding = false;
    menuCursor = menuSlideTo;
    renderMenu();
    return;
  }

  uint8_t t = (uint32_t)elapsed * 255 / MENU_SLIDE_MS;
  uint8_t eased = ((uint32_t)t * (510 - t)) / 255;
  renderMenuCarousel(menuSlideFrom, eased);
}


void menuEnter() {
  currentMode = MODE_MENU;
  menuSliding = false;
  renderMenu();
}

void menuStartSlideNext() {
  if (menuSliding) return;
  menuSlideFrom = menuCursor;
  menuSlideTo = (menuCursor + 1) % MENU_TOTAL_LEN;
  menuSlideAt = millis();
  menuFrameAt = 0;
  menuSliding = true;
  renderMenuCarousel(menuSlideFrom, 1);
}


struct MiniGame {
  const char* name;
  bool implemented;
};
static const MiniGame GAMES[] = {
  { "Flappy Bird", true },
  { "Dino Run",     true },
  { "Game 3",       false },
  { "Game 4",       false },
  { "Game 5",       false },
};
static const uint8_t GAMES_LEN = sizeof(GAMES) / sizeof(GAMES[0]);
uint8_t gamesCursor = 0;

void renderGamesList() {
  display.clearDisplay();
  drawFeatureHeader(0, "Mini Games");

  const int16_t rowH = 9;
  int16_t y = 15;
  for (uint8_t i = 0; i < GAMES_LEN; i++) {
    bool selected = (i == gamesCursor);
    uint16_t rowColor;
    if (selected) {


      display.fillRoundRect(1, y, OLED_W - 2, 8, 3, SSD1306_WHITE);
      rowColor = SSD1306_BLACK;
    } else {
      rowColor = SSD1306_WHITE;
    }
    display.setTextColor(rowColor);
    display.setCursor(4, y);
    display.print(i + 1);
    display.print(F(". "));
    display.print(GAMES[i].name);
    if (!GAMES[i].implemented) {


      int16_t lx = OLED_W - 9, ly = y + 1;
      display.drawRoundRect(lx + 1, ly, 3, 3, 1, rowColor);
      display.drawRect(lx, ly + 2, 5, 4, rowColor);
    }
    y += rowH;
  }

  display.setTextColor(SSD1306_WHITE);
  display.display();
}

void alarmSetEnter();
void stopwatchEnter();
void focusSetEnter();
void findPhoneEnter();
void diceEnter();
void foodEnter();


void menuConfirmSelect() {
  if (menuSliding) return;

  if (menuCursor == 0) {
    currentMode = MODE_GAMES;
    gamesCursor = 0;
    renderGamesList();
  } else if (menuCursor == 1) {
    alarmSetEnter();
  } else if (menuCursor == 2) {
    clockEnter();
  } else if (menuCursor == 3) {
    focusSetEnter();
  } else if (menuCursor == 4) {
    findPhoneEnter();
  } else if (menuCursor == 5) {
    diceEnter();
  } else if (menuCursor == 6) {
    foodEnter();
  } else if (menuCursor == MENU_ITEMS_LEN) {
    currentMode = MODE_FACE;
  } else {
    renderMenu();
  }
}

void flappyReset();
void dinoReset();


void gamesConfirmSelect() {
  if (GAMES[gamesCursor].implemented) {
    if (gamesCursor == 0) {
      flappyReset();
      currentMode = MODE_GAME_FLAPPY;
    } else if (gamesCursor == 1) {
      dinoReset();
      currentMode = MODE_GAME_DINO;
    }

  } else {
    renderGamesList();
  }
}


#define FLAPPY_GRAVITY        190.0f
#define FLAPPY_FLAP_VELOCITY  -85.0f
#define FLAPPY_BIRD_X            28
#define FLAPPY_BIRD_R             3
#define FLAPPY_PIPE_W            10
#define FLAPPY_PIPE_GAP          26
#define FLAPPY_PIPE_SPEED       55.0f
#define FLAPPY_PIPE_SPACING     62
#define FLAPPY_GROUND_Y          60
#define FLAPPY_MAX_PIPES          4

struct FlappyPipe {
  float x;
  uint8_t gapTop;
  bool scored;
  bool active;
};

float flappyBirdY;
float flappyBirdVel;
FlappyPipe flappyPipes[FLAPPY_MAX_PIPES];
uint16_t flappyScore;
bool flappyGameOver;
uint32_t flappyLastUpdateMs;
uint32_t flappyLastSpawnMs;

void flappySpawnPipe() {
  for (uint8_t i = 0; i < FLAPPY_MAX_PIPES; i++) {
    if (!flappyPipes[i].active) {
      flappyPipes[i].active = true;
      flappyPipes[i].scored = false;
      flappyPipes[i].x = OLED_W;
      uint8_t minGap = 6;
      uint8_t maxGap = FLAPPY_GROUND_Y - FLAPPY_PIPE_GAP - 6;
      flappyPipes[i].gapTop = random(minGap, maxGap);
      return;
    }
  }
}

void flappyReset() {
  flappyBirdY = OLED_H / 2;
  flappyBirdVel = 0;
  flappyScore = 0;
  flappyGameOver = false;
  for (uint8_t i = 0; i < FLAPPY_MAX_PIPES; i++) flappyPipes[i].active = false;
  flappyLastUpdateMs = millis();
  flappyLastSpawnMs = millis();
  flappySpawnPipe();
}


void flappyFlap() {
  if (flappyGameOver) {
    flappyReset();
    return;
  }
  flappyBirdVel = FLAPPY_FLAP_VELOCITY;
}

void flappyExitToList() {
  currentMode = MODE_GAMES;
  renderGamesList();
}

void flappyRender() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  for (uint8_t i = 0; i < FLAPPY_MAX_PIPES; i++) {
    if (!flappyPipes[i].active) continue;
    int16_t x = (int16_t)flappyPipes[i].x;
    display.fillRect(x, 0, FLAPPY_PIPE_W, flappyPipes[i].gapTop, SSD1306_WHITE);
    int16_t bottomY = flappyPipes[i].gapTop + FLAPPY_PIPE_GAP;
    display.fillRect(x, bottomY, FLAPPY_PIPE_W, FLAPPY_GROUND_Y - bottomY, SSD1306_WHITE);
  }

  display.drawFastHLine(0, FLAPPY_GROUND_Y, OLED_W, SSD1306_WHITE);
  display.fillCircle(FLAPPY_BIRD_X, (int16_t)flappyBirdY, FLAPPY_BIRD_R, SSD1306_WHITE);

  display.setCursor(2, 2);
  display.print(flappyScore);

  if (flappyGameOver) {
    display.setCursor(28, 28);
    display.print(F("GAME OVER"));
  }

  display.display();
}


void flappyUpdate() {
  uint32_t now = millis();
  uint32_t dtMs = now - flappyLastUpdateMs;
  if (dtMs < 33) return;
  flappyLastUpdateMs = now;
  float dt = dtMs / 1000.0f;

  if (!flappyGameOver) {
    flappyBirdVel += FLAPPY_GRAVITY * dt;
    flappyBirdY += flappyBirdVel * dt;
    if (flappyBirdY < 0) { flappyBirdY = 0; flappyBirdVel = 0; }

    if (now - flappyLastSpawnMs >= (uint32_t)(FLAPPY_PIPE_SPACING / FLAPPY_PIPE_SPEED * 1000.0f)) {
      flappyLastSpawnMs = now;
      flappySpawnPipe();
    }

    for (uint8_t i = 0; i < FLAPPY_MAX_PIPES; i++) {
      if (!flappyPipes[i].active) continue;
      flappyPipes[i].x -= FLAPPY_PIPE_SPEED * dt;
      if (flappyPipes[i].x + FLAPPY_PIPE_W < 0) { flappyPipes[i].active = false; continue; }

      if (!flappyPipes[i].scored && flappyPipes[i].x + FLAPPY_PIPE_W < FLAPPY_BIRD_X) {
        flappyPipes[i].scored = true;
        flappyScore++;
      }

      bool xOverlap = (FLAPPY_BIRD_X + FLAPPY_BIRD_R > flappyPipes[i].x) &&
                       (FLAPPY_BIRD_X - FLAPPY_BIRD_R < flappyPipes[i].x + FLAPPY_PIPE_W);
      if (xOverlap) {
        bool hitTop = flappyBirdY - FLAPPY_BIRD_R < flappyPipes[i].gapTop;
        bool hitBottom = flappyBirdY + FLAPPY_BIRD_R > flappyPipes[i].gapTop + FLAPPY_PIPE_GAP;
        if (hitTop || hitBottom) flappyGameOver = true;
      }
    }

    if (flappyBirdY + FLAPPY_BIRD_R >= FLAPPY_GROUND_Y) {
      flappyBirdY = FLAPPY_GROUND_Y - FLAPPY_BIRD_R;
      flappyGameOver = true;
    }
  }

  flappyRender();
}


#define DINO_GRAVITY          320.0f
#define DINO_JUMP_VELOCITY   -125.0f
#define DINO_X                   16
#define DINO_W                   10
#define DINO_H                   10
#define DINO_GROUND_Y            60
#define DINO_OBSTACLE_SPEED   65.0f
#define DINO_OBSTACLE_MIN_GAP    50
#define DINO_OBSTACLE_MAX_GAP    95
#define DINO_MAX_OBSTACLES        3
#define DINO_LEG_TOGGLE_MS      150
#define DINO_GROUND_DASH_SPACING 16
#define DINO_GROUND_DASH_W        6

struct DinoObstacle {
  float x;
  uint8_t w;
  uint8_t h;
  bool scored;
  bool active;
};

float dinoY;
float dinoVel;
bool dinoOnGround;
DinoObstacle dinoObstacles[DINO_MAX_OBSTACLES];
uint16_t dinoScore;
bool dinoGameOver;
uint32_t dinoLastUpdateMs;
uint32_t dinoLastSpawnMs;
uint32_t dinoNextSpawnGapMs;
bool dinoLegToggle;
uint32_t dinoLegToggleAt;
float dinoGroundScrollX;

void dinoSpawnObstacle() {
  for (uint8_t i = 0; i < DINO_MAX_OBSTACLES; i++) {
    if (!dinoObstacles[i].active) {
      dinoObstacles[i].active = true;
      dinoObstacles[i].scored = false;
      dinoObstacles[i].x = OLED_W;
      dinoObstacles[i].h = random(0, 2) ? 16 : 10;
      dinoObstacles[i].w = random(0, 3) == 0 ? 12 : 7;
      return;
    }
  }
}

void dinoReset() {
  dinoY = DINO_GROUND_Y - DINO_H;
  dinoVel = 0;
  dinoOnGround = true;
  dinoScore = 0;
  dinoGameOver = false;
  for (uint8_t i = 0; i < DINO_MAX_OBSTACLES; i++) dinoObstacles[i].active = false;
  dinoLastUpdateMs = millis();
  dinoLastSpawnMs = millis();
  dinoNextSpawnGapMs = (uint32_t)(random(DINO_OBSTACLE_MIN_GAP, DINO_OBSTACLE_MAX_GAP) / DINO_OBSTACLE_SPEED * 1000.0f);
  dinoLegToggle = false;
  dinoLegToggleAt = millis();
  dinoGroundScrollX = 0;
}


void dinoJump() {
  if (dinoGameOver) {
    dinoReset();
    return;
  }
  if (dinoOnGround) dinoVel = DINO_JUMP_VELOCITY;
}

void dinoExitToList() {
  currentMode = MODE_GAMES;
  renderGamesList();
}

void drawDino(int16_t x, int16_t y) {
  display.fillRect(x, y + 3, 7, 5, SSD1306_WHITE);
  display.fillRect(x + 5, y, 5, 4, SSD1306_WHITE);
  display.drawLine(x - 2, y + 7, x, y + 5, SSD1306_WHITE);
  if (dinoOnGround) {

    if (dinoLegToggle) {
      display.drawFastVLine(x + 1, y + 8, 2, SSD1306_WHITE);
      display.drawFastVLine(x + 5, y + 7, 3, SSD1306_WHITE);
    } else {
      display.drawFastVLine(x + 1, y + 7, 3, SSD1306_WHITE);
      display.drawFastVLine(x + 5, y + 8, 2, SSD1306_WHITE);
    }
  } else {

    display.drawFastVLine(x + 1, y + 8, 2, SSD1306_WHITE);
    display.drawFastVLine(x + 5, y + 8, 2, SSD1306_WHITE);
  }
}

void drawCactus(int16_t x, uint8_t w, uint8_t h) {
  int16_t topY = DINO_GROUND_Y - h;
  display.fillRect(x + (w / 2) - 1, topY, 3, h, SSD1306_WHITE);
  display.fillRect(x, topY + h / 3, 2, 3, SSD1306_WHITE);
  display.fillRect(x + w - 2, topY + h / 2, 2, 3, SSD1306_WHITE);
}

void dinoRender() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);


  for (int16_t x = (int16_t)dinoGroundScrollX; x < OLED_W; x += DINO_GROUND_DASH_SPACING) {
    display.drawFastHLine(x, DINO_GROUND_Y + 2, DINO_GROUND_DASH_W, SSD1306_WHITE);
  }
  display.drawFastHLine(0, DINO_GROUND_Y, OLED_W, SSD1306_WHITE);

  for (uint8_t i = 0; i < DINO_MAX_OBSTACLES; i++) {
    if (!dinoObstacles[i].active) continue;
    drawCactus((int16_t)dinoObstacles[i].x, dinoObstacles[i].w, dinoObstacles[i].h);
  }

  drawDino(DINO_X, (int16_t)dinoY);

  display.setCursor(2, 2);
  display.print(dinoScore);

  if (dinoGameOver) {
    display.setCursor(28, 28);
    display.print(F("GAME OVER"));
  }

  display.display();
}


void dinoUpdate() {
  uint32_t now = millis();
  uint32_t dtMs = now - dinoLastUpdateMs;
  if (dtMs < 33) return;
  dinoLastUpdateMs = now;
  float dt = dtMs / 1000.0f;

  if (!dinoGameOver) {
    dinoVel += DINO_GRAVITY * dt;
    dinoY += dinoVel * dt;
    float groundTopY = DINO_GROUND_Y - DINO_H;
    if (dinoY >= groundTopY) {
      dinoY = groundTopY;
      dinoVel = 0;
      dinoOnGround = true;
    } else {
      dinoOnGround = false;
    }

    if (dinoOnGround && now - dinoLegToggleAt >= DINO_LEG_TOGGLE_MS) {
      dinoLegToggleAt = now;
      dinoLegToggle = !dinoLegToggle;
    }

    dinoGroundScrollX -= DINO_OBSTACLE_SPEED * dt;
    if (dinoGroundScrollX <= -DINO_GROUND_DASH_SPACING) dinoGroundScrollX += DINO_GROUND_DASH_SPACING;

    if (now - dinoLastSpawnMs >= dinoNextSpawnGapMs) {
      dinoLastSpawnMs = now;
      dinoSpawnObstacle();
      dinoNextSpawnGapMs = (uint32_t)(random(DINO_OBSTACLE_MIN_GAP, DINO_OBSTACLE_MAX_GAP) / DINO_OBSTACLE_SPEED * 1000.0f);
    }

    for (uint8_t i = 0; i < DINO_MAX_OBSTACLES; i++) {
      if (!dinoObstacles[i].active) continue;
      dinoObstacles[i].x -= DINO_OBSTACLE_SPEED * dt;
      if (dinoObstacles[i].x + dinoObstacles[i].w < 0) { dinoObstacles[i].active = false; continue; }

      if (!dinoObstacles[i].scored && dinoObstacles[i].x + dinoObstacles[i].w < DINO_X) {
        dinoObstacles[i].scored = true;
        dinoScore++;
      }

      bool xOverlap = (DINO_X + DINO_W > dinoObstacles[i].x) &&
                      (DINO_X < dinoObstacles[i].x + dinoObstacles[i].w);
      if (xOverlap) {
        float dinoBottom = dinoY + DINO_H;
        float obstacleTop = DINO_GROUND_Y - dinoObstacles[i].h;
        if (dinoBottom > obstacleTop) dinoGameOver = true;
      }
    }
  }

  dinoRender();
}


uint32_t clockBaseMillis = 0;
uint32_t clockLastDrawTick = 0xFFFFFFFF;
bool clockUsedFallbackOnEnter = false;

static const char* CLOCK_DAY_NAMES[]   = {"Min", "Sen", "Sel", "Rab", "Kam", "Jum", "Sab"};
static const char* CLOCK_MONTH_NAMES[] = {"", "Jan", "Feb", "Mar", "Apr", "Mei", "Jun",
                                           "Jul", "Agu", "Sep", "Okt", "Nov", "Des"};

void clockEnter() {
  clockBaseMillis = millis();
  clockLastDrawTick = 0xFFFFFFFF;
}


void clockDrawCornerBrackets() {
  const uint8_t L = 9;
  display.drawFastHLine(0, 0, L, SSD1306_WHITE);
  display.drawFastVLine(0, 0, L, SSD1306_WHITE);
  display.drawFastHLine(OLED_W - L, 0, L, SSD1306_WHITE);
  display.drawFastVLine(OLED_W - 1, 0, L, SSD1306_WHITE);
  display.drawFastHLine(0, OLED_H - 1, L, SSD1306_WHITE);
  display.drawFastVLine(0, OLED_H - L, L, SSD1306_WHITE);
  display.drawFastHLine(OLED_W - L, OLED_H - 1, L, SSD1306_WHITE);
  display.drawFastVLine(OLED_W - 1, OLED_H - L, L, SSD1306_WHITE);
}


void drawAnalogClock(int16_t cx, int16_t cy, int16_t r, uint8_t hh, uint8_t mm, uint16_t color) {
  display.drawCircle(cx, cy, r, color);
  float minuteAngle = mm * 6.0f * DEG_TO_RAD;
  float hourAngle = ((hh % 12) + mm / 60.0f) * 30.0f * DEG_TO_RAD;
  int16_t hourLen = r - 6;
  int16_t minLen  = r - 3;
  int16_t hx = cx + (int16_t)(sinf(hourAngle) * hourLen);
  int16_t hy = cy - (int16_t)(cosf(hourAngle) * hourLen);
  int16_t mx = cx + (int16_t)(sinf(minuteAngle) * minLen);
  int16_t my = cy - (int16_t)(cosf(minuteAngle) * minLen);
  display.drawLine(cx, cy, hx, hy, color);
  display.drawLine(cx, cy, mx, my, color);
  display.fillCircle(cx, cy, 1, color);
}

void renderClock() {


  uint32_t tick = millis() / 500;
  if (tick == clockLastDrawTick) return;
  clockLastDrawTick = tick;
  bool colonOn = (tick % 2) == 0;

  bool synced = watch.isConnected() || watch.getYear() > 2020;

  uint8_t hh, mm;
  const char* dayStr;
  char dateBuf[12];

  if (synced) {
    hh = watch.getHour(true);
    mm = watch.getMinute();
    dayStr = CLOCK_DAY_NAMES[watch.getDayofWeek() % 7];
    snprintf(dateBuf, sizeof(dateBuf), "%02d %s %04d", watch.getDay(),
             CLOCK_MONTH_NAMES[watch.getMonth() + 1], watch.getYear());
  } else {


    uint32_t elapsedSec = (millis() - clockBaseMillis) / 1000;
    hh = (elapsedSec / 3600) % 24;
    mm = (elapsedSec / 60) % 60;
    dayStr = "---";
    snprintf(dateBuf, sizeof(dateBuf), "-- --- ----");
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);


  display.setCursor(2, 2);
  display.print(dayStr);
  display.drawFastVLine(48, 1, 12, SSD1306_WHITE);
  display.setCursor(54, 2);
  display.print(dateBuf);
  display.drawFastHLine(0, 14, OLED_W, SSD1306_WHITE);


  drawAnalogClock(22, 32, 13, hh, mm, SSD1306_WHITE);

  display.setTextSize(2);
  char buf[3];
  snprintf(buf, sizeof(buf), "%02u", hh);
  display.setCursor(52, 24); display.print(buf);
  display.setCursor(52 + 24, 24); display.print(colonOn ? ":" : " ");
  snprintf(buf, sizeof(buf), "%02u", mm);
  display.setCursor(52 + 36, 24); display.print(buf);

  display.drawFastHLine(0, 50, OLED_W, SSD1306_WHITE);


  display.setTextSize(1);
  if (synced) display.fillCircle(4, 57, 2, SSD1306_WHITE);
  else        display.drawCircle(4, 57, 2, SSD1306_WHITE);
  display.setCursor(10, 55);
  display.print(synced ? F("Chronos OK") : F("Blm sinkron"));

  if (watch.isConnected()) {
    display.drawFastVLine(95, 52, 12, SSD1306_WHITE);
    drawBatteryIcon(101, 54, watch.getPhoneBattery(), SSD1306_WHITE);
  }

  display.display();
}


bool navDataFlag = false;
bool navDismissed = false;

void exitNav() {
  currentMode = MODE_FACE;
  nextEmoji();
}

void drawNavFallbackIcon(int16_t x, int16_t y) {
  const int16_t cx = x + 24;
  display.fillTriangle(cx, y + 6, x + 10, y + 30, x + 38, y + 30, SSD1306_WHITE);
  display.fillRect(cx - 6, y + 26, 12, 20, SSD1306_WHITE);
}

void renderNav() {
  Navigation nav = watch.getNavigation();

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("== NAVIGASI =="));

  if (nav.hasIcon) {
    display.drawBitmap(0, 8, nav.icon, 48, 48, SSD1306_WHITE);
  } else {
    drawNavFallbackIcon(0, 8);
  }

  display.setTextSize(nav.title.length() <= 6 ? 2 : 1);
  display.setCursor(52, 8);
  display.print(nav.title);

  display.setTextSize(1);
  display.setCursor(52, 28);
  display.print(F("ke belokan"));
  display.setCursor(52, 40);
  display.print(F("Total jarak:"));
  display.setCursor(52, 49);
  display.print(nav.distance);

  String street = nav.directions;
  if (street.length() > 21) street = street.substring(0, 18) + "...";
  display.setCursor(0, 56);
  display.print(street);

  display.display();
  display.setTextWrap(true);
}


#define NOTIF_DISPLAY_MS  6000

bool notifFlag = false;
String notifApp = "";
String notifTitle = "";
String notifMessage = "";
uint32_t notifShownAt = 0;


void printWrapped(const String& text, int16_t startY, uint8_t maxCharsPerLine, uint8_t maxLines) {
  int16_t y = startY;
  uint16_t pos = 0;
  uint8_t lineCount = 0;
  uint16_t len = text.length();

  while (pos < len && lineCount < maxLines) {
    uint16_t remaining = len - pos;
    uint16_t take = min((uint16_t)maxCharsPerLine, remaining);
    bool isLastAllowedLine = (lineCount == maxLines - 1) && (pos + take < len);

    if (take == remaining) {

    } else {

      uint16_t breakAt = take;
      while (breakAt > 0 && text[pos + breakAt] != ' ') breakAt--;
      if (breakAt > 0) take = breakAt;


    }

    String line = text.substring(pos, pos + take);
    if (isLastAllowedLine) {

      if (line.length() > 3) line = line.substring(0, line.length() - 3) + "...";
      else line = "...";
    }

    display.setCursor(0, y);
    display.print(line);
    y += 8;
    lineCount++;

    pos += take;
    while (pos < len && text[pos] == ' ') pos++;
  }
}

void renderNotif() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);


  display.fillRect(0, 0, OLED_W, 9, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(1, 1);
  if (notifApp.length()) display.print(notifApp);
  else display.print(F("Notifikasi"));
  display.setTextColor(SSD1306_WHITE);


  String titleLine = notifTitle;
  if (titleLine.length() > 21) titleLine = titleLine.substring(0, 18) + "...";
  display.setCursor(0, 11);
  display.print(titleLine);


  printWrapped(notifMessage, 21, 21, 5);

  display.display();
}


#define CAM_FLASH_MS  400

bool camConfigFlag = false;
bool camReadyValue = false;
bool camShowingFlash = false;
uint32_t camFlashUntil = 0;


static const unsigned char PROGMEM image_camera_bits[] = {0x00,0x78,0x00,0x30,0x84,0x00,0x7f,0x7b,0x00,0xc0,0x00,0x80,0x91,0xc6,0x80,0x86,0x30,0x80,0x85,0xd0,0x80,0x8a,0x28,0x80,0x8a,0x28,0x80,0x8a,0x28,0x80,0x85,0xd0,0x80,0x86,0x30,0x80,0x91,0xc6,0x80,0xc0,0x00,0x80,0x7f,0xff,0x00,0x00,0x00,0x00};
static const unsigned char PROGMEM image_paint_3_bits[] = {0xff,0xff,0xff,0xff,0xff,0xf8,0xfc,0x00,0x00,0x00,0x00,0x08,0xc7,0xf0,0x00,0x00,0x00,0x08,0xc0,0x1f,0x00,0x00,0x00,0x08,0x80,0x01,0xf0,0x07,0xf0,0x08,0x00,0x00,0x1f,0xfc,0x10,0x08,0x00,0x00,0x00,0x00,0x0c,0x08,0x00,0x00,0x00,0x00,0x06,0x08,0x00,0x00,0x00,0x00,0x02,0x08,0x00,0x00,0x00,0x00,0x03,0x5c,0x00,0x00,0x00,0x00,0x01,0xfc,0x00,0x00,0x00,0x00,0x00,0xfc,0x00,0x00,0x00,0x00,0x00,0x7c,0x00,0x00,0x00,0x00,0x00,0x7c};
static const unsigned char PROGMEM image_paint_4_bits[] = {0x00,0x80,0xff,0x00,0xe0,0x00,0x05,0xff,0xff,0xff,0xff,0xf8,0x1f,0x8f,0xff,0xff,0xff,0xf8,0x3f,0x86,0x7f,0xff,0xff,0xf8,0x7f,0x8f,0xff,0xff,0xef,0xf8,0x7e,0xff,0xfc,0x0f,0xff,0xfc,0x7f,0xff,0xff,0xff,0xff,0xf8,0xff,0xff,0xff,0xff,0xfd,0xf8,0xff,0xff,0xff,0xff,0xff,0xf8,0xff,0xff,0xff,0xff,0xff,0xd8,0x7f,0xff,0xff,0xff,0xff,0x60,0x7f,0xff,0xff,0xff,0xff,0xc0,0x7f,0xff,0xff,0xff,0xff,0xe0,0x00,0x00,0x00,0xff,0x80,0x00};
static const unsigned char PROGMEM image_paint_5_bits[] = {0x38,0x78,0xf0};

void renderCameraReady() {
  display.clearDisplay();


  display.drawBitmap(55, 11, image_camera_bits, 17, 16, SSD1306_WHITE);

  display.drawRect(39, 32, 47, 15, SSD1306_WHITE);

  display.drawBitmap(40, 33, image_paint_3_bits, 46, 14, SSD1306_WHITE);
  display.drawBitmap(39, 33, image_paint_4_bits, 46, 14, SSD1306_WHITE);
  display.drawBitmap(46, 36, image_paint_5_bits, 5, 3, SSD1306_WHITE);

  display.setTextColor(SSD1306_BLACK);
  display.setTextWrap(false);
  display.setTextSize(1);
  display.setCursor(52, 36);
  display.print(F("FOTO"));

  display.display();
}

void renderCameraFlash() {

  display.clearDisplay();
  display.fillRect(0, 0, OLED_W, OLED_H, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setTextSize(2);
  display.setTextWrap(false);
  display.setCursor(28, 21);
  display.print(F("CEKREK"));
  display.display();
}


#define RING_BEEP_ON_MS   300
#define RING_BEEP_OFF_MS  200

bool     ringBeepOn = false;
uint32_t ringBeepToggleAt = 0;
const char* ringLine1 = "ALARM!";
const char* ringLine2 = "";

void buzzerOn() {
  if (BUZZER_PIN >= 0) tone(BUZZER_PIN, BUZZER_FREQ_HZ);
}
void buzzerOff() {
  if (BUZZER_PIN >= 0) noTone(BUZZER_PIN);
}


#define BEEP_TOUCH_FREQ_HZ  1000
#define BEEP_TOUCH_MS       40
#define BEEP_HOLD_FREQ_HZ   1600
#define BEEP_HOLD_MS        90

void beepTouch() {
  if (BUZZER_PIN >= 0) tone(BUZZER_PIN, BEEP_TOUCH_FREQ_HZ, BEEP_TOUCH_MS);
}
void beepHoldConfirm() {
  if (BUZZER_PIN >= 0) tone(BUZZER_PIN, BEEP_HOLD_FREQ_HZ, BEEP_HOLD_MS);
}

void renderRing(bool invert) {
  display.clearDisplay();
  if (invert) {
    display.fillRect(0, 0, OLED_W, OLED_H, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  } else {
    display.setTextColor(SSD1306_WHITE);
  }
  display.setTextSize(2);
  display.setCursor(4, 14);
  display.println(ringLine1);
  if (ringLine2[0] != '\0') {
    display.setCursor(4, 34);
    display.print(ringLine2);
  }
  display.display();
}


void ringEnter(const char* line1, const char* line2) {
  if (currentMode == MODE_RING) return;
  ringLine1 = line1;
  ringLine2 = line2;
  currentMode = MODE_RING;
  ringBeepOn = true;
  ringBeepToggleAt = millis();
  buzzerOn();
  renderRing(true);
}


void ringUpdate() {
  uint32_t now = millis();
  uint32_t interval = ringBeepOn ? RING_BEEP_ON_MS : RING_BEEP_OFF_MS;
  if (now - ringBeepToggleAt < interval) return;
  ringBeepToggleAt = now;
  ringBeepOn = !ringBeepOn;
  if (ringBeepOn) buzzerOn(); else buzzerOff();
  renderRing(ringBeepOn);
}


void ringDismiss() {
  buzzerOff();
  currentMode = MODE_FACE;
}


uint8_t alarmSetHour   = 7,  alarmSetMinute   = 0;
uint8_t alarmHour      = 7,  alarmMinute      = 0;
bool    alarmArmed     = false;
uint32_t alarmLastDrawSec = 0xFFFFFFFF;

void renderAlarmSet() {
  display.clearDisplay();
  drawFeatureHeader(1, "Atur Alarm");


  display.drawRoundRect(24, 15, 80, 28, 6, SSD1306_WHITE);

  char buf[6];
  snprintf(buf, sizeof(buf), "%02u:%02u", alarmSetHour, alarmSetMinute);
  display.setTextSize(2);
  display.setCursor(34, 21);
  display.print(buf);

  display.display();
}

void alarmSetEnter() {
  currentMode = MODE_ALARM_SET;
  renderAlarmSet();
}

void renderAlarmWait() {
  bool synced = watch.isConnected() || watch.getYear() > 2020;
  uint32_t sec = synced ? watch.getSecond() + watch.getMinute() * 60UL : 0;
  if (!synced) sec = (millis() / 1000) % 60;
  if (sec == alarmLastDrawSec) return;
  alarmLastDrawSec = sec;

  display.clearDisplay();
  drawFeatureHeader(1, "Alarm Aktif");

  display.drawRoundRect(24, 15, 80, 28, 6, SSD1306_WHITE);


  if (sec % 2 == 0) display.fillCircle(116, 4, 2, SSD1306_WHITE);
  else               display.drawCircle(116, 4, 2, SSD1306_WHITE);

  char buf[6];
  snprintf(buf, sizeof(buf), "%02u:%02u", alarmHour, alarmMinute);
  display.setTextSize(2);
  display.setCursor(34, 21);
  display.print(buf);

  display.setTextSize(1);
  display.setCursor(0, 46);
  if (!synced) display.print(F("! jam blm connect"));
  display.display();
}


void alarmConfirm() {
  alarmHour = alarmSetHour;
  alarmMinute = alarmSetMinute;
  alarmArmed = true;
  alarmLastDrawSec = 0xFFFFFFFF;
  currentMode = MODE_ALARM_WAIT;
  renderAlarmWait();
}

void alarmCancel() {
  alarmArmed = false;
  currentMode = MODE_FACE;
}


bool     swRunning = false;
uint32_t swElapsedBaseMs = 0;
uint32_t swStartedAtMs = 0;
uint32_t swLastDrawCs = 0xFFFFFFFF;

uint32_t swElapsedMs() {
  return swElapsedBaseMs + (swRunning ? (millis() - swStartedAtMs) : 0);
}

void renderStopwatch() {
  uint32_t ms = swElapsedMs();
  uint32_t cs = ms / 10;
  if (cs == swLastDrawCs) return;
  swLastDrawCs = cs;

  uint32_t totalSec = ms / 1000;
  uint16_t hund = (ms % 1000) / 10;

  display.clearDisplay();
  drawFeatureHeader(2, "Stopwatch");

  display.drawRoundRect(8, 15, 112, 28, 6, SSD1306_WHITE);

  char buf[9];
  snprintf(buf, sizeof(buf), "%02lu:%02lu.%02u", totalSec / 60, totalSec % 60, hund);
  display.setTextSize(2);
  display.setCursor(16, 21);
  display.print(buf);


  const int16_t ix = 60, iy = 49;
  if (swRunning) {

    display.fillRect(ix, iy, 2, 8, SSD1306_WHITE);
    display.fillRect(ix + 5, iy, 2, 8, SSD1306_WHITE);
  } else {

    display.fillTriangle(ix, iy, ix, iy + 8, ix + 7, iy + 4, SSD1306_WHITE);
  }

  display.display();
}

void stopwatchEnter() {
  currentMode = MODE_STOPWATCH;
  swLastDrawCs = 0xFFFFFFFF;
  renderStopwatch();
}


void stopwatchToggle() {
  uint32_t now = millis();
  if (swRunning) {
    swElapsedBaseMs += now - swStartedAtMs;
    swRunning = false;
  } else {
    swStartedAtMs = now;
    swRunning = true;
  }
  swLastDrawCs = 0xFFFFFFFF;
  renderStopwatch();
}

void stopwatchReset() {
  swRunning = false;
  swElapsedBaseMs = 0;
  swLastDrawCs = 0xFFFFFFFF;
  renderStopwatch();
}


#define FOCUS_STEP_SEC    300
#define FOCUS_MIN_SEC     300
#define FOCUS_DEFAULT_SEC 1500
#define FOCUS_MAX_SEC     (90UL * 60)

uint32_t focusSetSec  = FOCUS_DEFAULT_SEC;
uint32_t focusEndAtMs = 0;
bool     focusArmed   = false;
uint32_t focusLastDrawSec = 0xFFFFFFFF;

void renderFocusSet() {
  display.clearDisplay();
  drawFeatureHeader(3, "Fokus Time");

  display.drawRoundRect(24, 15, 80, 28, 6, SSD1306_WHITE);

  char buf[6];
  snprintf(buf, sizeof(buf), "%02lu:%02lu", focusSetSec / 60, focusSetSec % 60);
  display.setTextSize(2);
  display.setCursor(34, 21);
  display.print(buf);

  display.display();
}

void focusSetEnter() {
  currentMode = MODE_FOCUS_SET;
  renderFocusSet();
}


void focusSetAdjust() {
  focusSetSec += FOCUS_STEP_SEC;
  if (focusSetSec > FOCUS_MAX_SEC) focusSetSec = FOCUS_MIN_SEC;
  renderFocusSet();
}

void renderFocusRun() {
  uint32_t now = millis();
  uint32_t remaining = (focusEndAtMs > now) ? (focusEndAtMs - now + 999) / 1000 : 0;
  if (remaining == focusLastDrawSec) return;
  focusLastDrawSec = remaining;

  display.clearDisplay();
  drawFeatureHeader(3, "Fokus Jalan");

  display.drawRoundRect(24, 15, 80, 28, 6, SSD1306_WHITE);

  char buf[6];
  snprintf(buf, sizeof(buf), "%02lu:%02lu", remaining / 60, remaining % 60);
  display.setTextSize(2);
  display.setCursor(34, 21);
  display.print(buf);


  const int16_t barX = 8, barY = 49, barW = 112, barH = 4;
  display.drawRect(barX, barY, barW, barH, SSD1306_WHITE);
  if (focusSetSec > 0) {
    float frac = 1.0f - ((float)remaining / (float)focusSetSec);
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    int16_t fillW = (int16_t)((barW - 2) * frac);
    if (fillW > 0) display.fillRect(barX + 1, barY + 1, fillW, barH - 2, SSD1306_WHITE);
  }

  display.display();
}


void focusStart() {
  focusEndAtMs = millis() + focusSetSec * 1000UL;
  focusArmed = true;
  focusLastDrawSec = 0xFFFFFFFF;
  currentMode = MODE_FOCUS_RUN;
  renderFocusRun();
}

void focusCancel() {
  focusArmed = false;
  currentMode = MODE_FACE;
}


#define FIND_PHONE_DURATION_MS (30UL * 1000)
#define FIND_ANIM_MS            120
#define FIND_WAVE_RING_GAP      9
#define FIND_WAVE_MAX_R         28
#define FIND_FAIL_DISPLAY_MS    2500

uint32_t findPhoneEndAtMs   = 0;
uint32_t findAnimLastTick   = 0;
uint16_t findAnimPhase      = 0;
uint32_t findFailAt         = 0;

void renderFindPhoneFail() {
  display.clearDisplay();
  drawFeatureHeader(4, "Cari HP");
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.println(F("Robot blm konek ke"));
  display.print(F("app Chronos di HP."));
  display.display();
}

void renderFindPhone() {
  display.clearDisplay();
  drawFeatureHeader(4, "Cari HP");

  const int16_t cx = 64, cy = 40;

  for (uint8_t i = 0; i < 3; i++) {
    int16_t r = 6 + ((findAnimPhase + i * FIND_WAVE_RING_GAP) % FIND_WAVE_MAX_R);
    display.drawCircle(cx, cy, r, SSD1306_WHITE);
  }


  display.fillRect(cx - 7, cy - 13, 14, 24, SSD1306_BLACK);
  display.drawRoundRect(cx - 7, cy - 13, 14, 24, 3, SSD1306_WHITE);
  display.drawFastHLine(cx - 4, cy - 10, 8, SSD1306_WHITE);
  display.drawCircle(cx, cy + 8, 1, SSD1306_WHITE);

  display.display();
}


void findPhoneEnter() {
  if (!watch.isConnected()) {
    findFailAt = millis();
    currentMode = MODE_FIND_PHONE_FAIL;
    renderFindPhoneFail();
    return;
  }
  watch.findPhone(true);
  findPhoneEndAtMs = millis() + FIND_PHONE_DURATION_MS;
  findAnimPhase = 0;
  findAnimLastTick = 0;
  currentMode = MODE_FIND_PHONE;
  renderFindPhone();
}


void findPhoneUpdate() {
  uint32_t now = millis();
  if (now >= findPhoneEndAtMs) {
    currentMode = MODE_FACE;
    return;
  }
  if (now - findAnimLastTick < FIND_ANIM_MS) return;
  findAnimLastTick = now;
  findAnimPhase = (findAnimPhase + 2) % FIND_WAVE_MAX_R;
  renderFindPhone();
}


void findPhoneCancel() {
  watch.findPhone(false);
  currentMode = MODE_FACE;
}


#define DICE_ANIM_MS           70
#define DICE_ANIM_DURATION_MS 650
#define DICE_MAX_COUNT          4


static const uint8_t DICE_PIPS[6][6] = {
  {4, 255, 255, 255, 255, 255},
  {0, 8, 255, 255, 255, 255},
  {0, 4, 8, 255, 255, 255},
  {0, 2, 6, 8, 255, 255},
  {0, 2, 4, 6, 8, 255},
  {0, 2, 3, 5, 6, 8},
};
static const uint8_t DICE_PIP_COUNT[6] = {1, 2, 3, 4, 5, 6};

static const uint8_t DICE_SIDE_OPTIONS[]  = {4, 6, 8, 10, 12, 20};
static const uint8_t DICE_SIDE_OPTIONS_LEN = sizeof(DICE_SIDE_OPTIONS) / sizeof(DICE_SIDE_OPTIONS[0]);

uint8_t  diceSidesIndex = 1;
uint8_t  diceCount      = 1;
uint8_t  diceValues[DICE_MAX_COUNT]      = {1, 1, 1, 1};
uint8_t  diceFinalValues[DICE_MAX_COUNT] = {1, 1, 1, 1};
bool     diceRolling     = false;
uint32_t diceRollStartAt = 0;
uint32_t diceLastAnimAt  = 0;

uint8_t diceSides() {
  return DICE_SIDE_OPTIONS[diceSidesIndex];
}

uint8_t diceRandomFace(uint8_t sides) {
  return (esp_random() % sides) + 1;
}


void drawDieTile(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t value, uint8_t sides) {
  uint8_t radius = (w < h ? w : h) / 6;
  if (radius < 2) radius = 2;
  display.fillRoundRect(x, y, w, h, radius, SSD1306_WHITE);

  if (sides == 6) {
    int16_t rx[3] = {(int16_t)(x + w * 2 / 10), (int16_t)(x + w / 2), (int16_t)(x + w * 8 / 10)};
    int16_t ry[3] = {(int16_t)(y + h * 2 / 10), (int16_t)(y + h / 2), (int16_t)(y + h * 8 / 10)};
    uint8_t pipR = (w < 40) ? 2 : 3;
    uint8_t count = DICE_PIP_COUNT[value - 1];
    for (uint8_t i = 0; i < count; i++) {
      uint8_t pos = DICE_PIPS[value - 1][i];
      uint8_t row = pos / 3, col = pos % 3;
      display.fillCircle(rx[col], ry[row], pipR, SSD1306_BLACK);
    }
  } else {
    display.setTextColor(SSD1306_BLACK);
    display.setTextSize(w < 40 ? 1 : 2);
    char buf[4];
    snprintf(buf, sizeof(buf), "%u", value);
    uint8_t charW = (w < 40) ? 6 : 12;
    uint8_t textW = strlen(buf) * charW;
    uint8_t textH = (w < 40) ? 8 : 16;
    display.setCursor(x + ((int16_t)w - (int16_t)textW) / 2, y + ((int16_t)h - (int16_t)textH) / 2);
    display.print(buf);
  }
}

void renderDice() {
  display.clearDisplay();


  char hdr[10];
  snprintf(hdr, sizeof(hdr), "d%u x%u", diceSides(), diceCount);
  drawFeatureHeader(5, hdr);

  const int16_t areaY = 16, areaH = 39;
  const uint8_t cols = (diceCount > 1) ? 2 : 1;
  const uint8_t rows = (diceCount + cols - 1) / cols;
  const int16_t gap = 3, margin = 4;

  int16_t tileH = (areaH - gap * (rows - 1)) / rows;
  int16_t tileW = (cols == 1) ? tileH : (int16_t)((OLED_W - margin * 2 - gap * (cols - 1)) / cols);
  int16_t gridW = cols * tileW + gap * (cols - 1);
  int16_t startX = (OLED_W - gridW) / 2;


  int16_t jx = 0, jy = 0;
  if (diceRolling) {
    jx = (int16_t)(esp_random() % 5) - 2;
    jy = (int16_t)(esp_random() % 5) - 2;
  }

  uint16_t total = 0;
  for (uint8_t i = 0; i < diceCount; i++) {
    uint8_t col = i % cols, row = i / cols;
    int16_t x = startX + col * (tileW + gap) + jx;
    int16_t y = areaY + row * (tileH + gap) + jy;
    drawDieTile(x, y, tileW, tileH, diceValues[i], diceSides());
    total += diceValues[i];
  }


  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  char tbuf[14];
  snprintf(tbuf, sizeof(tbuf), "Total: %u", total);
  uint8_t tw = strlen(tbuf) * 6;
  display.setCursor((OLED_W - tw) / 2, OLED_H - 8);
  display.print(tbuf);

  display.display();
}

void diceEnter() {
  currentMode = MODE_DICE;
  diceRolling = false;
  renderDice();
}


void diceRoll() {
  if (diceRolling) return;
  uint8_t sides = diceSides();
  for (uint8_t i = 0; i < diceCount; i++) {
    diceFinalValues[i] = diceRandomFace(sides);
  }
  diceRolling = true;
  diceRollStartAt = millis();
  diceLastAnimAt = 0;
  renderDice();
}


void diceCycleSides() {
  if (diceRolling) return;
  diceSidesIndex = (diceSidesIndex + 1) % DICE_SIDE_OPTIONS_LEN;
  renderDice();
}


void diceCycleCount() {
  if (diceRolling) return;
  diceCount = (diceCount % DICE_MAX_COUNT) + 1;
  renderDice();
}


void diceUpdate() {
  if (!diceRolling) return;
  uint32_t now = millis();
  uint8_t sides = diceSides();
  if (now - diceRollStartAt >= DICE_ANIM_DURATION_MS) {
    diceRolling = false;
    for (uint8_t i = 0; i < diceCount; i++) diceValues[i] = diceFinalValues[i];
    renderDice();
    return;
  }
  if (now - diceLastAnimAt < DICE_ANIM_MS) return;
  diceLastAnimAt = now;
  for (uint8_t i = 0; i < diceCount; i++) diceValues[i] = diceRandomFace(sides);
  renderDice();
}


#define FOOD_ANIM_MS           70
#define FOOD_ANIM_DURATION_MS 900

static const char* FOOD_MAKANAN[] = {
  "Nasi Goreng", "Rendang", "Sate Ayam", "Soto Ayam", "Bakso",
  "Mie Ayam", "Gado-Gado", "Nasi Padang", "Pempek", "Gudeg",
  "Rawon", "Ketoprak", "Nasi Uduk", "Ayam Geprek", "Seblak",
  "Martabak", "Nasi Kuning", "Sop Buntut", "Tahu Gejrot", "Cimol",
  "Batagor", "Lumpia Semarang", "Coto Makassar", "Dimsum Mentai",
  "Ayam Goreng", "Ayam Bakar", "Sate Padang", "Sate Maranggi",
  "Lontong Sayur", "Ketupat Sayur", "Karedok", "Pecel Lele",
  "Empal Gentong", "Tongseng", "Tengkleng", "Gulai Kambing",
  "Ayam Betutu", "Lawar Bali", "Kerak Telor", "Soto Betawi",
  "Soto Lamongan", "Soto Banjar", "Bubur Ayam", "Nasi Kebuli",
  "Rujak Cingur", "Mie Aceh", "Sate Lilit", "Klepon",
  "Onde-Onde", "Cireng", "Cilok", "Risoles", "Serabi",
  "Lemper", "Bika Ambon", "Kue Cubit", "Gacoan",
};
static const uint8_t FOOD_MAKANAN_LEN = sizeof(FOOD_MAKANAN) / sizeof(FOOD_MAKANAN[0]);

static const char* FOOD_MINUMAN[] = {
  "Es Teh Manis", "Es Jeruk", "Kopi Tubruk", "Kopi Susu Gula Aren",
  "Es Cendol", "Es Dawet", "Es Campur", "Wedang Jahe", "Teh Tarik",
  "Bandrek", "Es Kelapa Muda", "Jamu Kunyit Asam",
  "Es Doger", "Sekoteng", "Bajigur", "Es Teler", "Es Pisang Ijo",
  "Wedang Uwuh", "Wedang Ronde", "Kopi Joss", "Es Timun Serut",
  "Es Selendang Mayang", "Cendol Durian",
   "Kunyit Asam", "Air Kelapa Muda", "Susu Jahe", "Kopi Aren",
  "Teh Poci", "Macha", "Es Kopyor", "Nutrisari", "Boba", "Mixue",
};
static const uint8_t FOOD_MINUMAN_LEN = sizeof(FOOD_MINUMAN) / sizeof(FOOD_MINUMAN[0]);

uint8_t  foodCategory    = 0;
uint8_t  foodResultIndex = 0;
uint8_t  foodFinalIndex  = 0;
bool     foodRolling     = false;
uint32_t foodRollStartAt = 0;
uint32_t foodLastAnimAt  = 0;

uint8_t foodCurrentLen() {
  return (foodCategory == 0) ? FOOD_MAKANAN_LEN : FOOD_MINUMAN_LEN;
}
const char* foodNameAt(uint8_t idx) {
  return (foodCategory == 0) ? FOOD_MAKANAN[idx] : FOOD_MINUMAN[idx];
}


void drawForkKnifeIcon(int16_t x, int16_t y, uint16_t color) {
  display.drawFastVLine(x,     y, 7, color);
  display.drawFastVLine(x + 2, y, 5, color);
  display.drawFastVLine(x + 4, y, 7, color);
  display.drawLine(x + 8, y, x + 10, y + 7, color);
}
void drawCupIcon(int16_t x, int16_t y, uint16_t color) {
  display.drawRoundRect(x + 1, y + 3, 7, 5, 1, color);
  display.drawLine(x + 2, y, x + 2, y + 2, color);
  display.drawLine(x + 5, y - 1, x + 5, y + 2, color);
  display.drawLine(x + 8, y, x + 8, y + 2, color);
}

void renderFood() {
  display.clearDisplay();
  display.setTextSize(1);


  const char* label = (foodCategory == 0) ? "Makanan" : "Minuman";
  uint8_t textW = strlen(label) * 6;
  int16_t chipW = 6 + 10 + 3 + textW + 5;
  display.fillRoundRect(0, 0, chipW, 10, 5, SSD1306_WHITE);
  if (foodCategory == 0) drawForkKnifeIcon(4, 1, SSD1306_BLACK);
  else                   drawCupIcon(4, 1, SSD1306_BLACK);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(17, 1);
  display.print(label);
  display.setTextColor(SSD1306_WHITE);
  display.drawFastHLine(0, 13, OLED_W, SSD1306_WHITE);


  display.drawRoundRect(4, 16, 120, 26, 6, SSD1306_WHITE);

  const char* name = foodNameAt(foodResultIndex);
  uint8_t nameLen = strlen(name);
  uint8_t size = (nameLen <= 10) ? 2 : 1;
  display.setTextSize(size);
  int16_t nameTextW = (int16_t)nameLen * (size * 6);
  int16_t tx = (OLED_W - nameTextW) / 2;
  if (tx < 0) tx = 0;
  int16_t ty = 29 - (size * 8) / 2;

  int16_t jx = 0;
  if (foodRolling) jx = (int16_t)(esp_random() % 5) - 2;
  display.setCursor(tx + jx, ty);
  display.print(name);

  display.display();
}

void foodEnter() {
  currentMode = MODE_FOOD;
  foodRolling = false;
  foodResultIndex = 0;
  renderFood();
}


void foodRoll() {
  if (foodRolling) return;
  foodFinalIndex = esp_random() % foodCurrentLen();
  foodRolling = true;
  foodRollStartAt = millis();
  foodLastAnimAt = 0;
  renderFood();
}


void foodToggleCategory() {
  if (foodRolling) return;
  foodCategory = foodCategory ? 0 : 1;
  foodResultIndex = 0;
  renderFood();
}


void foodUpdate() {
  if (!foodRolling) return;
  uint32_t now = millis();
  if (now - foodRollStartAt >= FOOD_ANIM_DURATION_MS) {
    foodRolling = false;
    foodResultIndex = foodFinalIndex;
    renderFood();
    return;
  }
  if (now - foodLastAnimAt < FOOD_ANIM_MS) return;
  foodLastAnimAt = now;
  foodResultIndex = esp_random() % foodCurrentLen();
  renderFood();
}


void bgTimersUpdate() {
  if (alarmArmed) {
    bool synced = watch.isConnected() || watch.getYear() > 2020;
    if (synced && watch.getHour(true) == alarmHour && watch.getMinute() == alarmMinute
        && watch.getSecond() == 0) {
      alarmArmed = false;
      ringEnter("ALARM!", "");
    }
  }
  if (focusArmed && millis() >= focusEndAtMs) {
    focusArmed = false;
    ringEnter("FOKUS", "SELESAI!");
  }
}


#define TAP_DEBOUNCE_MS      50
#define MULTITAP_WINDOW_MS   400
#define LONG_PRESS_MS        800
#define HOLD_HALF_MS       400
#define HOLD_FULL_MS       800
#define HOLD_CONFIRM_MS   1500
#define HOLD_BAR_SHOW_MS   120
#define HOLD_BAR_FRAME_MS   30


void handleTapCount(uint8_t count) {
  if (currentMode == MODE_NAV) return;

  if (currentMode == MODE_CAMERA) {
    if (watch.isCameraReady()) {
      watch.capturePhoto();
      camShowingFlash = true;
      camFlashUntil = millis() + CAM_FLASH_MS;
      renderCameraFlash();
    }
    return;
  }


  if (currentMode == MODE_ALARM_WAIT || currentMode == MODE_FOCUS_RUN || currentMode == MODE_FIND_PHONE) return;


  if (currentMode == MODE_ALARM_SET) {
    if (count == 1) {
      alarmSetMinute = (alarmSetMinute + 5) % 60;
      renderAlarmSet();
    } else if (count == 2) {
      alarmSetHour = (alarmSetHour + 1) % 24;
      renderAlarmSet();
    } else {
      menuEnter();
    }
    return;
  }

  if (currentMode == MODE_DICE) {
    if (count == 1) {
      diceRoll();
    } else if (count == 2) {
      diceCycleSides();
    } else {
      menuEnter();
    }
    return;
  }


  if (currentMode == MODE_FOOD) {
    if (count == 1) {
      foodRoll();
    } else if (count == 2) {
      foodToggleCategory();
    } else {
      menuEnter();
    }
    return;
  }

  if (count == 1) {
    switch (currentMode) {
      case MODE_FACE:
        nextEmoji();
        break;
      case MODE_GAMES:
        gamesCursor = (gamesCursor + 1) % GAMES_LEN;
        renderGamesList();
        break;
      case MODE_MENU:
        menuStartSlideNext();
        break;
      case MODE_FOCUS_SET:
        focusSetAdjust();
        break;
      case MODE_STOPWATCH:
        stopwatchToggle();
        break;
      default:


        currentMode = MODE_FACE;
        break;
    }
  } else if (count == 2) {


    menuEnter();
  } else if (count == 3) {

  } else if (count >= 4) {

    currentMode = MODE_CLOCK;
    clockEnter();
  }

}

uint8_t  holdStage = 0;
bool     holdBarShown = false;
uint32_t holdBarDrawAt = 0;

void beepHoldHalf() {
  if (BUZZER_PIN >= 0) tone(BUZZER_PIN, 1300, 30);
}
void beepHoldAction() {
  if (BUZZER_PIN >= 0) tone(BUZZER_PIN, 2200, 160);
}

bool holdBarEnabled() {
  switch (currentMode) {
    case MODE_GAME_FLAPPY:
    case MODE_GAME_DINO:
    case MODE_RING:
    case MODE_NAV:
    case MODE_CAMERA:
      return false;
    default:
      return true;
  }
}

void drawHoldBar(uint32_t held) {
  const int16_t barX = 8, barW = 112, barY = 58, barH = 4;
  display.fillRect(0, 57, OLED_W, 7, SSD1306_BLACK);
  display.drawRect(barX, barY, barW, barH, SSD1306_WHITE);

  uint32_t h = (held > HOLD_FULL_MS) ? HOLD_FULL_MS : held;
  int16_t fillW = (int16_t)((uint32_t)(barW - 2) * h / HOLD_FULL_MS);
  if (fillW > 0) display.fillRect(barX + 1, barY + 1, fillW, barH - 2, SSD1306_WHITE);

  display.drawFastVLine(barX + barW / 2, 57, 2, SSD1306_WHITE);

  if (held > HOLD_FULL_MS) {
    uint32_t e = held - HOLD_FULL_MS;
    uint32_t span = HOLD_CONFIRM_MS - HOLD_FULL_MS;
    if (e > span) e = span;
    int16_t w = (int16_t)((uint32_t)barW * e / span);
    if (w > 0) display.drawFastHLine(barX, 63, w, SSD1306_WHITE);
  }
  display.display();
}

void redrawCurrentScreen() {
  switch (currentMode) {
    case MODE_MENU:            renderMenu(); break;
    case MODE_GAMES:           renderGamesList(); break;
    case MODE_CLOCK:           clockLastDrawTick = 0xFFFFFFFF; renderClock(); break;
    case MODE_ALARM_SET:       renderAlarmSet(); break;
    case MODE_ALARM_WAIT:      alarmLastDrawSec = 0xFFFFFFFF; renderAlarmWait(); break;
    case MODE_STOPWATCH:       swLastDrawCs = 0xFFFFFFFF; renderStopwatch(); break;
    case MODE_FOCUS_SET:       renderFocusSet(); break;
    case MODE_FOCUS_RUN:       focusLastDrawSec = 0xFFFFFFFF; renderFocusRun(); break;
    case MODE_FIND_PHONE:      renderFindPhone(); break;
    case MODE_FIND_PHONE_FAIL: renderFindPhoneFail(); break;
    case MODE_DICE:            renderDice(); break;
    case MODE_FOOD:            renderFood(); break;
    case MODE_NOTIF:           renderNotif(); break;
    default: break;
  }
}

void holdConfirmAction() {
  switch (currentMode) {
    case MODE_MENU:        menuConfirmSelect();  break;
    case MODE_GAMES:       gamesConfirmSelect(); break;
    case MODE_GAME_FLAPPY: flappyExitToList();   break;
    case MODE_GAME_DINO:   dinoExitToList();     break;
    case MODE_ALARM_SET:   alarmConfirm();       break;
    case MODE_ALARM_WAIT:  alarmCancel();        break;
    case MODE_STOPWATCH:   stopwatchReset();     break;
    case MODE_FOCUS_SET:   focusStart();         break;
    case MODE_FOCUS_RUN:   focusCancel();        break;
    case MODE_FIND_PHONE:  findPhoneCancel();    break;
    case MODE_DICE:        diceCycleCount();     break;

    // BARU: tahan untuk keluar dari navigasi
    case MODE_NAV:
      navDismissed = true;
      exitNav();
      break;

    default: break;
  }
}

bool touchDown = false;
bool touchRawPrev = false;
uint32_t touchEdgeAt = 0;
uint32_t pressStartAt = 0;
uint32_t lastTapReleaseAt = 0;
uint8_t tapCount = 0;
bool tapDecisionPending = false;
bool longPressFired = false;
bool suppressNextTapRelease = false;

bool touchIsTouchedRaw() {
  if (TOUCH_PIN < 0) return false;
#if TOUCH_USE_DIGITAL


  int val = digitalRead(TOUCH_PIN);
  return TOUCH_DIGITAL_ACTIVE_HIGH ? (val == HIGH) : (val == LOW);
#else
  #if SOC_TOUCH_SENSOR_NUM > 0
    return touchRead(TOUCH_PIN) < TOUCH_THRESHOLD;
  #else
    return false;
  #endif
#endif
}

void touchUpdate() {
  uint32_t now = millis();
  bool raw = touchIsTouchedRaw();

  if (raw != touchRawPrev) {
    touchEdgeAt = now;
    touchRawPrev = raw;
  }
  bool stable = (now - touchEdgeAt) >= TAP_DEBOUNCE_MS ? raw : touchDown;

  // sentuh baru
  if (stable && !touchDown) {
    touchDown = true;
    pressStartAt = now;
    longPressFired = false;
    holdStage = 0;
    holdBarShown = false;

    if (currentMode != MODE_RING) beepTouch();

    if (currentMode == MODE_GAME_FLAPPY) {
      flappyFlap();
    } else if (currentMode == MODE_GAME_DINO) {
      dinoJump();
    } else if (currentMode == MODE_RING) {
      ringDismiss();
      suppressNextTapRelease = true;
    }
  }

  // sedang ditahan
  if (stable && touchDown && !longPressFired) {
    uint32_t held = now - pressStartAt;
    if (holdBarEnabled()) {
      if (held >= HOLD_BAR_SHOW_MS && now - holdBarDrawAt >= HOLD_BAR_FRAME_MS) {
        holdBarDrawAt = now;
        holdBarShown = true;
        drawHoldBar(held);
      }
      if (holdStage < 1 && held >= HOLD_HALF_MS) {
        holdStage = 1;
        beepHoldHalf();
      }
      if (holdStage < 2 && held >= HOLD_FULL_MS) {
        holdStage = 2;
        beepHoldConfirm();
      }
      if (held >= HOLD_CONFIRM_MS) {
        longPressFired = true;
        holdStage = 3;
        holdBarShown = false;
        beepHoldAction();
        redrawCurrentScreen();
        holdConfirmAction();
      }
    } else if (held >= LONG_PRESS_MS) {
      longPressFired = true;
      beepHoldConfirm();
      holdConfirmAction();
    }
  }

  // dilepas
  if (!stable && touchDown) {
    touchDown = false;
    uint32_t held = now - pressStartAt;

    if (suppressNextTapRelease) {
      suppressNextTapRelease = false;
    } else if (!longPressFired && currentMode != MODE_GAME_FLAPPY && currentMode != MODE_GAME_DINO) {
      if (holdBarShown) {
        holdBarShown = false;
        redrawCurrentScreen();
      }

      uint8_t clicks = 0;
      if (holdBarEnabled()) {
        if (held >= HOLD_FULL_MS)      clicks = 2;
        else if (held >= HOLD_HALF_MS) clicks = 1;
      }

      if (clicks > 0) {
        uint8_t total = tapCount + clicks;
        tapCount = 0;
        tapDecisionPending = false;
        handleTapCount(total);
      } else {
        tapCount++;
        lastTapReleaseAt = now;
        tapDecisionPending = true;
        if (tapCount >= 4) {
          handleTapCount(tapCount);
          tapCount = 0;
          tapDecisionPending = false;
        }
      }
    }
  }

  if (tapDecisionPending && !touchDown && (now - lastTapReleaseAt) > MULTITAP_WINDOW_MS) {
    handleTapCount(tapCount);
    tapCount = 0;
    tapDecisionPending = false;
  }
}

void inputSetup() {
  if (BTN_POKE_PIN >= 0) pinMode(BTN_POKE_PIN, INPUT_PULLUP);
  if (BTN_MODE_PIN >= 0) pinMode(BTN_MODE_PIN, INPUT_PULLUP);
#if TOUCH_USE_DIGITAL


  if (TOUCH_PIN >= 0) pinMode(TOUCH_PIN, INPUT);
#endif

  if (BUZZER_PIN >= 0) pinMode(BUZZER_PIN, OUTPUT);
}

void inputUpdate() {

  if (BTN_POKE_PIN >= 0 && digitalRead(BTN_POKE_PIN) == LOW) {
    reactWith("love");
  }

  touchUpdate();


}


void renderUpdate() {
  switch (currentMode) {
    case MODE_FACE:
      moodUpdate();
      break;
    case MODE_MENU:
      menuAnimUpdate();
      break;
    case MODE_GAMES:
    case MODE_NAV:


      break;
    case MODE_NOTIF:


      if (millis() - notifShownAt >= NOTIF_DISPLAY_MS) {
        currentMode = MODE_FACE;
      }
      break;
    case MODE_CAMERA:


      if (camShowingFlash && millis() >= camFlashUntil) {
        camShowingFlash = false;
        renderCameraReady();
      }
      break;
    case MODE_CLOCK:
      renderClock();
      break;
    case MODE_GAME_FLAPPY:
      flappyUpdate();
      break;
    case MODE_GAME_DINO:
      dinoUpdate();
      break;
    case MODE_ALARM_SET:
    case MODE_FOCUS_SET:


      break;
    case MODE_ALARM_WAIT:
      renderAlarmWait();
      break;
    case MODE_STOPWATCH:
      renderStopwatch();
      break;
    case MODE_FOCUS_RUN:
      renderFocusRun();
      break;
    case MODE_RING:
      ringUpdate();
      break;
    case MODE_FIND_PHONE:
      findPhoneUpdate();
      break;
    case MODE_FIND_PHONE_FAIL:


      if (millis() - findFailAt >= FIND_FAIL_DISPLAY_MS) {
        currentMode = MODE_FACE;
      }
      break;
    case MODE_DICE:
      diceUpdate();
      break;
    case MODE_FOOD:
      foodUpdate();
      break;
  }
}


void motionSetup() {

}

void motionUpdate() {


}


void onChronosConnect(bool connected) {
  if (connected) {
    Serial.println("Chronos: HP konek!");

  } else {
    Serial.println("Chronos: HP disconnect.");
  }
}

void onChronosNotification(Notification n) {
  Serial.print("Notifikasi diterima dari: ");
  Serial.println(n.app);


  notifApp = n.app;
  notifTitle = n.title;
  notifMessage = n.message;
  notifFlag = true;
}


void onChronosConfig(Config config, uint32_t a, uint32_t b) {
  if (config == CF_NAV_DATA) {


    Serial.print("CF_NAV_DATA diterima, active=");
    Serial.println(a);
    navDataFlag = true;
  } else if (config == CF_NAV_ICON) {


    Serial.println(F("CF_NAV_ICON diterima (ikon arah update)"));
    navDataFlag = true;
  } else if (config == CF_CAMERA) {
    Serial.print("CF_CAMERA diterima, ready=");
    Serial.println(b);
    camReadyValue = (b != 0);
    camConfigFlag = true;
  }
}

void netSetup() {
  watch.setConnectionCallback(onChronosConnect);
  watch.setNotificationCallback(onChronosNotification);
  watch.setConfigurationCallback(onChronosConfig);
  watch.begin();
  Serial.println(" M.O.C.A siap, menunggu koneksi...");
}

void netUpdate() {
  watch.loop();

  if (navDataFlag) if (!watch.isConnected()) {
  navDismissed = false;
  if (currentMode == MODE_NAV) exitNav();
}

if (navDataFlag) {
  navDataFlag = false;
  Navigation nav = watch.getNavigation();

  if (!nav.active) {
    navDismissed = false;
    if (currentMode == MODE_NAV) exitNav();
  } else if (!navDismissed &&
             currentMode != MODE_RING && currentMode != MODE_CAMERA &&
             currentMode != MODE_FIND_PHONE &&
             currentMode != MODE_GAME_FLAPPY && currentMode != MODE_GAME_DINO) {
    currentMode = MODE_NAV;
    renderNav();
  }
}

  if (notifFlag) {
    notifFlag = false;


    if (currentMode != MODE_NAV && currentMode != MODE_GAME_FLAPPY && currentMode != MODE_GAME_DINO && currentMode != MODE_CAMERA) {
      currentMode = MODE_NOTIF;
      notifShownAt = millis();
      renderNotif();
    }
  }

  if (camConfigFlag) {
    camConfigFlag = false;
    if (camReadyValue) {

      currentMode = MODE_CAMERA;
      camShowingFlash = false;
      renderCameraReady();
    } else if (currentMode == MODE_CAMERA) {

      currentMode = MODE_FACE;
    }
  }
}


void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());

  if (I2C_SDA >= 0 && I2C_SCL >= 0) {
    Wire.begin(I2C_SDA, I2C_SCL);
  } else {
    Wire.begin();
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 init gagal - cek wiring/address");
    while (true) delay(1000);
  }
  display.clearDisplay();
  display.display();

  inputSetup();
  motionSetup();
  netSetup();

  currentMode = MODE_FACE;
  nextEmoji();
}

void loop() {
  inputUpdate();
  renderUpdate();
  motionUpdate();
  netUpdate();
  bgTimersUpdate();
}
