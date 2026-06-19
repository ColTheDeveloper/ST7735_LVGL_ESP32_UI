#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define TFT_CS    10
#define TFT_DC     9
#define TFT_RST    8

#define TFT_MOSI  11
#define TFT_SCLK  12

#define SYNC_PIN       0
#define HEADER_H       24
#define FOOTER_H       3
#define PROGRESS_Y     157
#define CARD_X         4
#define CARD_Y         26
#define CARD_W         120
#define CARD_H         118
#define EQ_BARS        11
#define EQ_MAX_H       10
#define EQ_Y           146
#define EQ_BAR_W       7
#define EQ_GAP         3
#define VIZ_MS         45
#define TEXT_PAD       6
#define LINE_H         11
#define MAX_WRAP       4
#define SLIDE_MS       450
#define FRAME_MS       16
#define BPM            90
#define BEAT_MS        (60000 / BPM)
#define INTRO_BEATS    18

#define COLOR_BG        0x0000
#define COLOR_CARD      0x10A2
#define COLOR_BORDER    0x39E7
#define COLOR_ACCENT    0xFD20
#define COLOR_TITLE     0xFFE0
#define COLOR_ARTIST    0x9492
#define COLOR_LYRIC     0xFFFF
#define COLOR_LYRIC_DIM 0x5ACB
#define COLOR_HIGHLIGHT 0x07FF
#define COLOR_MUTED     0x4A49
#define COLOR_EQ_LO     0x2945
#define COLOR_EQ_HI     0x07FF

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

struct LyricLine {
  const char *text;
  uint8_t beats;
};

const LyricLine lyrics[] = {
  {"Fibadi yen se mi le se,",       3},
  {"so I had to open up",           3},
  {"I dey go through things,",      2},
  {"it's complicated, but",         2},
  {"you're the one for me, oh",     4},
  {"You sabi play when you",        2},
  {"whine waist, you go take",      2},
  {"money, oh",                     3},
  {"You just dey whine me,",        2},
  {"it's complicated how I",        2},
  {"feel for you, oh",              4},
//   {"",                                4},
  {"Oh, Paloma, I'm alone now",     4},
  {"In the corner, holdin'",         2},
  {"back my tears as he",           2}, 
  {"holds ya",                      3},
  {"the last drink that I",     2},
  {"ordered, it ain't sweet",       2},
  {"like rum and soda",             4},
  {"Your hands are on his",         2},
  {"shoulders",                     2},
  {"It should have been me,",       2},
  {"not the other",                 2},
  {"Other way 'round, not with",    2},
  {"an imposter",                 3},
  {"Don't show him the things",     2},
  {"I showed ya",                   4},
//   {"",                                3},
  {"Please, don't show him",        2},
  {"the things I showed ya",        2},
  {"Don't show him the things",     2},
  {"I showed ya",                   2},
  {"Just don't show him",           2},
  {"the things I showed ya",        2},
  {"Don't show him the things",     3},
//   {"",                                5},
  {"Ojogbon professor,",            3},
  {"me I no like bo se soro",        3},
  {"si mi, you go leave literature",    3},
  {"You're a smooth criminal",      3},
  {"I bought you this,",            2},
  {"I bought you this,",            2},
  {"sare wa gba ko gbeni wa",       3},
  {"It is partial, you know,",      3},
  {"I'm demolishing emotions",      3},
  {"I'm feeling 'cause I built",    2},
  {"it up for you",                 3},
  {"Ojogbon professor,",            3},
  {"me I no like bo se soro",        3},
  {"si mi, you should know",        5},
//   {"",                                3},
  {"Oh, Paloma, I'm alone now",     4},
  {"In the corner, holdin'",         2},
  {"back my tears as he",           2},
  {"holds ya",                      3},
  {"But the last drink that I",     2},
  {"ordered, it ain't sweet",       2},
  {"like rum and soda",             4},
  {"Your hands are on his",         2},
  {"shoulders",                     2},
  {"It should have been me,",       2},
  {"not the other",                 2},
  {"Other way 'round, not with",    2},
  {"an imposter",                 3},
  {"Don't show him the things",     2},
  {"I showed ya",                   4},
//   {"",                                3},
  {"Please, don't show him",        2},
  {"the things I showed ya",        2},
  {"Don't show him the things",     2},
  {"I showed ya",                   2},
  {"Just don't show him",           2},
  {"the things I showed ya",        2},
  {"Don't show him the things",     3},
//   {"",                                3},
  {"Oh, Paloma, I'm alone now",     4},
  {"In the corner, holdin'",         2},
  {"back my tears as he",           2},
  {"holds ya",                      3},
  {"But the last drink that I",     2},
  {"ordered, it ain't sweet",       2},
  {"like rum and soda",             4},
  {"Your hands are on his",         2},
  {"shoulders",                     2},
  {"It should have been me,",       2},
  {"not the other",                 2},
  {"Other way 'round, not with",    2},
  {"an imposter",                 3},
  {"Don't show him the things",     2},
  {"I showed ya",                   8},
};

const int lyricCount = sizeof(lyrics) / sizeof(lyrics[0]);

uint32_t lineStartMs[sizeof(lyrics) / sizeof(lyrics[0])];

char wrapLines[MAX_WRAP][24];
int wrapLineCount = 0;

int currentLine = 0;
int nextLine = 1;
int slideBlockH = LINE_H;
bool sliding = false;
bool synced = false;
uint32_t songStartMs = 0;
uint32_t slideStartMs = 0;
uint32_t lastFrameMs = 0;
uint32_t lastVizMs = 0;
int targetLine = 0;

uint8_t eqHeights[EQ_BARS];
uint8_t eqTargets[EQ_BARS];

uint32_t pseudoRand(uint32_t seed) {
  return seed * 1103515245 + 12345;
}

int beatBounce(uint32_t phaseMs) {
  if (phaseMs >= BEAT_MS) {
    return 0;
  }
  if (phaseMs < BEAT_MS / 2) {
    return (int)(phaseMs * EQ_MAX_H / (BEAT_MS / 2));
  }
  return EQ_MAX_H - (int)((phaseMs - BEAT_MS / 2) * EQ_MAX_H / (BEAT_MS / 2));
}

int slideOffsetForElapsed(uint32_t elapsedMs) {
  if (elapsedMs >= SLIDE_MS) {
    return slideBlockH;
  }

  float p = (float)elapsedMs / (float)SLIDE_MS;
  float eased = p < 0.5f
    ? 2.0f * p * p
    : 1.0f - ((-2.0f * p + 2.0f) * (-2.0f * p + 2.0f)) / 2.0f;

  return (int)(eased * slideBlockH + 0.5f);
}

void buildTimeline() {
  uint32_t t = INTRO_BEATS * BEAT_MS;
  lineStartMs[0] = t;

  for (int i = 1; i < lyricCount; i++) {
    t += lyrics[i - 1].beats * BEAT_MS;
    lineStartMs[i] = t;
  }
}

int lineForSongTime(uint32_t songTimeMs) {
  for (int i = 1; i < lyricCount; i++) {
    if (songTimeMs < lineStartMs[i]) {
      return i - 1;
    }
  }
  return lyricCount - 1;
}

bool fitsWidth(const char *text) {
  int16_t x1, y1;
  uint16_t w, h;
  tft.setTextSize(1);
  tft.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  return w <= (CARD_W - 2 * TEXT_PAD);
}

int wrapText(const char *text) {
  wrapLineCount = 0;

  if (text == nullptr || text[0] == '\0') {
    return 0;
  }

  if (fitsWidth(text)) {
    strncpy(wrapLines[0], text, sizeof(wrapLines[0]) - 1);
    wrapLines[0][sizeof(wrapLines[0]) - 1] = '\0';
    return 1;
  }

  char word[20];
  char current[24];
  current[0] = '\0';
  const char *p = text;

  while (*p && wrapLineCount < MAX_WRAP) {
    while (*p == ' ') {
      p++;
    }
    if (*p == '\0') {
      break;
    }

    int wi = 0;
    while (*p && *p != ' ' && wi < (int)sizeof(word) - 1) {
      word[wi++] = *p++;
    }
    word[wi] = '\0';

    char trial[24];
    if (current[0] == '\0') {
      strncpy(trial, word, sizeof(trial) - 1);
    } else {
      snprintf(trial, sizeof(trial), "%s %s", current, word);
    }
    trial[sizeof(trial) - 1] = '\0';

    if (fitsWidth(trial)) {
      strncpy(current, trial, sizeof(current) - 1);
      current[sizeof(current) - 1] = '\0';
    } else {
      if (current[0] != '\0') {
        strncpy(wrapLines[wrapLineCount], current, sizeof(wrapLines[0]) - 1);
        wrapLines[wrapLineCount][sizeof(wrapLines[0]) - 1] = '\0';
        wrapLineCount++;
        strncpy(current, word, sizeof(current) - 1);
        current[sizeof(current) - 1] = '\0';
      } else {
        strncpy(wrapLines[wrapLineCount], word, sizeof(wrapLines[0]) - 1);
        wrapLines[wrapLineCount][sizeof(wrapLines[0]) - 1] = '\0';
        wrapLineCount++;
        current[0] = '\0';
      }
    }
  }

  if (current[0] != '\0' && wrapLineCount < MAX_WRAP) {
    strncpy(wrapLines[wrapLineCount], current, sizeof(wrapLines[0]) - 1);
    wrapLines[wrapLineCount][sizeof(wrapLines[0]) - 1] = '\0';
    wrapLineCount++;
  }

  return wrapLineCount;
}

int blockHeightForText(const char *text) {
  int lines = wrapText(text);
  if (lines == 0) {
    return LINE_H;
  }
  return lines * LINE_H;
}

uint16_t colorForLine(const char *text, uint16_t baseColor) {
  if (text == nullptr || text[0] == '\0') {
    return baseColor;
  }
  if (strstr(text, "rum and soda") != nullptr ||
      strstr(text, "Paloma") != nullptr) {
    return COLOR_HIGHLIGHT;
  }
  return baseColor;
}

void drawMusicNote(int16_t x, int16_t y, uint16_t color) {
  tft.fillCircle(x, y + 5, 3, color);
  tft.fillRect(x + 2, y, 2, 6, color);
  tft.fillRect(x + 2, y, 5, 2, color);
}

void drawHeaderMusic(uint32_t animTimeMs) {
  const int cx = 114;
  const int cy = 13;

  tft.fillRect(98, 0, 30, HEADER_H - 2, COLOR_BG);
  drawMusicNote(104, 3, COLOR_ACCENT);

  uint32_t phase = animTimeMs % BEAT_MS;
  int ring = 4 + phase * 5 / BEAT_MS;
  tft.drawCircle(cx, cy, ring, COLOR_HIGHLIGHT);

  if (phase < BEAT_MS / 4) {
    tft.fillCircle(cx, cy, 2, COLOR_ACCENT);
  }
}

void updateEqTargets(uint32_t animTimeMs) {
  uint32_t beat = animTimeMs / BEAT_MS;
  uint32_t phase = animTimeMs % BEAT_MS;
  int bounce = beatBounce(phase);

  for (int i = 0; i < EQ_BARS; i++) {
    uint32_t seed = pseudoRand(beat * 13 + i * 29 + 7);
    int base = 2 + (seed >> 16) % 5;
    int wave = ((seed >> 8) % 3) + bounce / 2;
    int h = base + wave;
    eqTargets[i] = (uint8_t)(h > EQ_MAX_H ? EQ_MAX_H : h);
  }
}

void drawEqualizer() {
  int totalW = EQ_BARS * EQ_BAR_W + (EQ_BARS - 1) * EQ_GAP;
  int startX = (tft.width() - totalW) / 2;
  int bottomY = EQ_Y + EQ_MAX_H;

  tft.fillRect(0, EQ_Y - 1, tft.width(), EQ_MAX_H + 1, COLOR_BG);

  for (int i = 0; i < EQ_BARS; i++) {
    if (eqHeights[i] < eqTargets[i]) {
      eqHeights[i]++;
    } else if (eqHeights[i] > eqTargets[i]) {
      eqHeights[i]--;
    }

    int x = startX + i * (EQ_BAR_W + EQ_GAP);
    int h = eqHeights[i];
    int y = bottomY - h;

    uint16_t color = COLOR_EQ_LO;
    if (h > EQ_MAX_H * 2 / 3) {
      color = COLOR_EQ_HI;
    } else if (h > EQ_MAX_H / 3) {
      color = COLOR_ACCENT;
    }

    tft.fillRoundRect(x, y, EQ_BAR_W, h, 2, color);
  }
}

void drawMusicViz(uint32_t animTimeMs) {
  updateEqTargets(animTimeMs);
  drawEqualizer();
  drawHeaderMusic(animTimeMs);
}

void drawStaticChrome() {
  tft.fillScreen(COLOR_BG);

  tft.fillRect(0, HEADER_H - 2, tft.width(), 2, COLOR_ACCENT);

  tft.setTextColor(COLOR_TITLE);
  tft.setTextSize(1);
  tft.setCursor(6, 4);
  tft.print("Rum & Soda");

  tft.setTextColor(COLOR_ARTIST);
  tft.setCursor(6, 14);
  tft.print("BNXN & Sarz");

  tft.fillRoundRect(CARD_X, CARD_Y, CARD_W, CARD_H, 6, COLOR_CARD);
  tft.drawRoundRect(CARD_X, CARD_Y, CARD_W, CARD_H, 6, COLOR_BORDER);

  for (int i = 0; i < EQ_BARS; i++) {
    eqHeights[i] = 2;
    eqTargets[i] = 2;
  }

  drawMusicViz(0);
  tft.fillRect(2, PROGRESS_Y, tft.width() - 4, FOOTER_H, COLOR_MUTED);
}

void drawProgress(uint32_t songTime, uint32_t songEndMs) {
  int barW = tft.width() - 4;
  int fillW = 0;

  if (songEndMs > 0) {
    fillW = (int)((uint64_t)songTime * barW / songEndMs);
    if (fillW > barW) {
      fillW = barW;
    }
  }

  tft.fillRect(2, PROGRESS_Y, barW, FOOTER_H, COLOR_MUTED);
  if (fillW > 0) {
    tft.fillRect(2, PROGRESS_Y, fillW, FOOTER_H, COLOR_ACCENT);
  }
}

void clearLyricCard() {
  tft.fillRoundRect(CARD_X + 1, CARD_Y + 1, CARD_W - 2, CARD_H - 2, 5, COLOR_CARD);
}

void drawWrappedBlock(const char *text, int16_t yOffset, uint16_t color) {
  int lines = wrapText(text);
  if (lines == 0) {
    return;
  }

  int blockH = lines * LINE_H;
  int startY = CARD_Y + (CARD_H - blockH) / 2 + yOffset;
  uint16_t lineColor = colorForLine(text, color);

  tft.setTextSize(1);
  for (int i = 0; i < lines; i++) {
    int16_t x1, y1;
    uint16_t w, h;
    tft.getTextBounds(wrapLines[i], 0, 0, &x1, &y1, &w, &h);

    int16_t x = CARD_X + (CARD_W - (int16_t)w) / 2;
    if (x < CARD_X + TEXT_PAD) {
      x = CARD_X + TEXT_PAD;
    }

    tft.setTextColor(lineColor);
    tft.setCursor(x, startY + i * LINE_H);
    tft.print(wrapLines[i]);
  }
}

void drawCurrentLine() {
  clearLyricCard();
  slideBlockH = blockHeightForText(lyrics[currentLine].text);
  drawWrappedBlock(lyrics[currentLine].text, 0, COLOR_LYRIC);
}

void drawSlideFrame(int offset) {
  clearLyricCard();

  int outH = blockHeightForText(lyrics[currentLine].text);
  int inH = blockHeightForText(lyrics[nextLine].text);
  slideBlockH = max(outH, inH);

  drawWrappedBlock(lyrics[currentLine].text, -offset, COLOR_LYRIC_DIM);
  drawWrappedBlock(lyrics[nextLine].text, slideBlockH - offset, COLOR_LYRIC);
}

void drawSyncPrompt() {
  clearLyricCard();

  drawMusicNote(CARD_X + CARD_W / 2 - 2, CARD_Y + 18, COLOR_ACCENT);

  tft.setTextSize(1);
  tft.setTextColor(COLOR_ACCENT);
  tft.setCursor(CARD_X + 10, CARD_Y + CARD_H / 2 - 6);
  tft.print("Press BOOT");

  tft.setTextColor(COLOR_LYRIC);
  tft.setCursor(CARD_X + 8, CARD_Y + CARD_H / 2 + 8);
  tft.print("when song starts");

  tft.setTextColor(COLOR_ARTIST);
  tft.setCursor(CARD_X + 28, CARD_Y + CARD_H / 2 + 22);
  tft.print("to sync");
}

void beginSlideTo(int toLine) {
  if (toLine == currentLine || sliding) {
    return;
  }

  nextLine = toLine;
  sliding = true;
  slideStartMs = millis();
  lastFrameMs = 0;
}

void syncSong() {
  songStartMs = millis();
  synced = true;
  currentLine = 0;
  targetLine = 0;
  sliding = false;
  drawStaticChrome();
  drawCurrentLine();
  Serial.println("Synced to song start");
}

void setup() {
  Serial.begin(115200);
  pinMode(SYNC_PIN, INPUT_PULLUP);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  SPI.setFrequency(20000000);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);

  buildTimeline();
  drawStaticChrome();
  drawSyncPrompt();

  Serial.printf("Timeline: %lu ms (~%lu s) at %d BPM\n",
                lineStartMs[lyricCount - 1],
                lineStartMs[lyricCount - 1] / 1000,
                BPM);
}

void loop() {
  if (digitalRead(SYNC_PIN) == LOW) {
    delay(30);
    if (digitalRead(SYNC_PIN) == LOW) {
      syncSong();
      while (digitalRead(SYNC_PIN) == LOW) {
        delay(10);
      }
    }
  }

  uint32_t now = millis();
  uint32_t animTime = synced ? (now - songStartMs) : now;

  if (now - lastVizMs >= VIZ_MS) {
    drawMusicViz(animTime);
    lastVizMs = now;
  }

  if (!synced) {
    return;
  }

  uint32_t songTime = animTime;
  uint32_t songEndMs = lineStartMs[lyricCount - 1] +
                       lyrics[lyricCount - 1].beats * BEAT_MS;

  drawProgress(songTime, songEndMs);

  if (songTime >= songEndMs) {
    synced = false;
    sliding = false;
    drawSyncPrompt();
    drawProgress(0, songEndMs);
    Serial.println("Song finished — press BOOT to sync again");
    return;
  }

  targetLine = lineForSongTime(songTime);

  if (!sliding && targetLine != currentLine) {
    beginSlideTo(targetLine);
  }

  if (!sliding) {
    return;
  }

  if (lastFrameMs != 0 && now - lastFrameMs < FRAME_MS) {
    return;
  }
  lastFrameMs = now;

  uint32_t elapsed = now - slideStartMs;
  if (elapsed >= SLIDE_MS) {
    currentLine = nextLine;
    sliding = false;

    if (targetLine != currentLine) {
      beginSlideTo(targetLine);
    } else {
      drawCurrentLine();
    }
    return;
  }

  drawSlideFrame(slideOffsetForElapsed(elapsed));
}
