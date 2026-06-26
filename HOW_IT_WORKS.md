# How the Flappy Game Code Works

This document walks through `src/main.cpp` from power-on to gameplay, explaining what each part of the code does and how the pieces fit together.

## Overview

This is a one-button Flappy Bird-style game for an **ESP32-S3** with a **128×160 ST7735 TFT display**. The player presses a single button to flap upward, avoids scrolling pipe obstacles, and tries to beat their high score. The high score is saved to flash memory so it survives reboots.

```
Power on → setup() → Title screen → Gameplay loop → Game over → Retry
```

---

## 1. Hardware & Libraries

### Pin definitions

| Symbol    | GPIO | Purpose              |
|-----------|------|----------------------|
| `TFT_CS`  | 10   | Display chip select  |
| `TFT_DC`  | 9    | Data/command select  |
| `TFT_RST` | 8    | Display reset        |
| `TFT_MOSI`| 11   | SPI data out         |
| `TFT_SCLK`| 12   | SPI clock            |
| `BTN_PIN` | 18   | Flap / start button  |

### Libraries

- **Arduino** — `setup()` / `loop()`, timing, GPIO
- **SPI** — talks to the display
- **Preferences** — saves the high score in ESP32 flash (NVS)
- **Adafruit_GFX / Adafruit_ST7735** — drawing shapes, text, and colors on the screen

### Screen layout

The display is 128×160 pixels. During gameplay the top **14px** (`HUD_H`) is reserved for the score bar. Obstacles and the bird only use the area below that line.

```
┌────────────────────┐  y = 0
│  SCORE: 3          │  HUD bar (14px)
├────────────────────┤  y = HUD_H
│                    │
│   🐤    ████       │  play area
│         ████       │
│                    │
└────────────────────┘  y = 160
```

---

## 2. Global State

All game data lives in global variables at the top of the file.

### Game state machine

```cpp
enum GameState { PLAYING, GAME_OVER };
```

- **PLAYING** — physics, obstacles, and input run every frame
- **GAME_OVER** — the overlay is shown; the next button press restarts

### Scores

- `score` — current run (resets each game)
- `bestScore` — all-time high (loaded from flash at boot, saved when beaten)

### Player physics

| Variable     | Role                                      |
|--------------|-------------------------------------------|
| `playerY`    | Vertical position (float for smooth motion) |
| `playerVel`  | Vertical speed                            |
| `GRAVITY`    | Pulls the bird down each frame (+0.45)    |
| `FLAP_VEL`   | Upward impulse on button press (-5.5)     |
| `PLAYER_X`   | Fixed horizontal position (x = 22)        |
| `PLAYER_R`   | Bird radius (6px)                         |

### Obstacles

Each obstacle is a struct:

```cpp
struct Obstacle {
  int x;       // left edge (scrolls left)
  int gapY;    // vertical center of the gap
  bool scored; // true once the player has passed it
};
```

Constants control difficulty:

- `MAX_OBS = 2` — two pipes on screen at once
- `OBS_W = 14` — pipe width
- `GAP_H = 80` — height of the fly-through gap
- `OBS_SPEED = 2` — pixels moved left per frame

### Frame timing

The game targets ~30 FPS (`FRAME_MS = 32`). `loop()` returns early if not enough time has passed, so updates stay at a steady rate.

---

## 3. Program Flow: `setup()`

`setup()` runs once when the board powers on or resets.

```
setup()
  │
  ├─ Serial.begin(115200)
  ├─ pinMode(BTN_PIN, INPUT_PULLUP)
  ├─ randomSeed(esp_random())
  ├─ loadBestScore()          ← read high score from flash
  │
  ├─ SPI + display init
  │    SPI.begin(...)
  │    tft.initR(INITR_BLACKTAB)
  │    tft.setRotation(0)
  │
  ├─ showTitleScreen()        ← wait for button press
  │
  ├─ resetGame()              ← score = 0, place bird & pipes
  ├─ tft.fillScreen(BLACK)
  ├─ drawHUD()
  ├─ drawObstacle() × MAX_OBS
  ├─ drawPlayer()
  └─ lastFrame = millis()
```

### High score persistence

```cpp
loadBestScore()  // opens NVS namespace "flappy", reads key "best"
saveBestScore()  // writes bestScore back to flash
updateBestScore() // if score > bestScore, update and save
```

Preferences (NVS) keeps data across power cycles. `resetGame()` does **not** clear `bestScore`.

---

## 4. Title Screen

### `drawTitleScreen(t)`

Draws one frame of the animated title screen:

1. Sky background (`COLOR_SKY`)
2. Header band with **FLAPPY** title and saved **BEST** score
3. Two decorative pipes and a bobbing preview bird
4. Ground strip at the bottom
5. Blinking **PRESS TO START** button (toggles every ~450 ms)

The bird bobs using a simple timer: `((t / 140) % 10) - 5` pixels.

### `showTitleScreen()`

Blocks in a `while` loop, redrawing every 30 ms until the button is pressed. After a press it debounces (200 ms delay, then waits for release) so the game does not start from a held button.

---

## 5. Main Loop: `loop()`

Every iteration checks whether a full frame has elapsed, then branches on `state`:

```
loop()
  │
  ├─ if not enough time → return (skip frame)
  │
  ├─ PLAYING
  │    ├─ updatePlaying()
  │    └─ if died → drawGameOver()
  │
  └─ GAME_OVER
       └─ if button pressed → clear screen, resetGame(), redraw everything
```

---

## 6. Gameplay: `updatePlaying()`

This is the core of the game. It runs once per frame while `state == PLAYING`.

### Step 1 — Input

```cpp
if (buttonPressed()) {
  playerVel = FLAP_VEL;
}
```

`buttonPressed()` detects a **rising edge**: the button was released last frame and is pressed now. The pin uses `INPUT_PULLUP`, so pressed = `LOW`.

### Step 2 — Player physics

```cpp
playerVel += GRAVITY;
playerY += playerVel;
```

Gravity accelerates the bird downward. Each flap sets velocity to a fixed upward value (not additive), which keeps control consistent.

### Step 3 — Screen bounds

- **Top** — bird cannot go above the HUD (`HUD_H + 2`)
- **Bottom** — falling off the screen triggers `GAME_OVER`

### Step 4 — Obstacle loop

For each obstacle:

1. **Move left** — `o.x -= OBS_SPEED`
2. **Score** — when the pipe’s right edge passes the bird (`o.x + OBS_W < PLAYER_X`) and it has not been scored yet, increment `score`
3. **Recycle** — when a pipe leaves the left edge, erase it, find the rightmost pipe, and spawn a new one off the right side with a random `gapY`
4. **Redraw** — erase the old position, draw at the new position (partial screen update, not full refresh)
5. **Collision** — if the bird overlaps the pipe horizontally **and** is not fully inside the gap, game over

Collision logic:

```
inX   = bird circle overlaps pipe column
inGap = bird circle is entirely between gapTop and gapBot
hit   = inX && !inGap
```

### Step 5 — Redraw player

If `playerY` changed, erase the bird at the old Y and draw at the new Y. This avoids redrawing the whole screen each frame.

### Step 6 — Update HUD

When `score` changes, `drawHUD()` redraws the top score bar.

---

## 7. Drawing Functions

### Bird

`drawBirdAt(x, y)` — yellow circle, black eye, orange beak  
`drawPlayer()` — draws the bird at `PLAYER_X` and `playerY`  
`erasePlayer(py)` — black rectangle over the previous position

### Obstacles

`drawObstacle(o)` — two green rectangles (top and bottom pipe) plus darker caps (`COLOR_PIPE_CAP`). Pipes start at `y = HUD_H`, not `y = 0`, so they never cover the score.

`eraseObstacle(o)` — black rectangle over the pipe column, also starting at `HUD_H`.

### HUD

`drawHUD()` — navy panel (`COLOR_PANEL`), cyan separator line, white **SCORE:** text.

### Game over

`drawGameOver()` — centered panel showing final score, best score, and **Press to retry**.

---

## 8. Game Reset

### `resetGame()`

Called when starting a new run (after title screen or after game over). It:

- Sets `state = PLAYING`
- Sets `score = 0`
- Centers the bird vertically
- Clears velocity
- Calls `initObstacles()`

### `initObstacles()` / `resetObstacle()`

Places pipes off the right edge of the screen, spaced evenly. Each new pipe gets a random gap center:

```cpp
gapY = random(HUD_H + GAP_H/2 + 4, SCREEN_H - GAP_H/2 - 4)
```

This keeps the gap fully inside the play area below the HUD.

---

## 9. End-to-End Lifecycle

```
┌─────────────┐
│  Power on   │
└──────┬──────┘
       ▼
┌─────────────┐
│   setup()   │  init hardware, load best score
└──────┬──────┘
       ▼
┌─────────────┐
│ Title screen│  animated, shows BEST, wait for press
└──────┬──────┘
       ▼
┌─────────────┐
│ resetGame() │  score = 0, spawn pipes & bird
└──────┬──────┘
       ▼
┌─────────────────────────────────────┐
│            loop() forever           │
│  ┌───────────────────────────────┐  │
│  │ PLAYING: physics + obstacles  │  │
│  │   button → flap               │  │
│  │   pass pipe → score++         │  │
│  │   hit pipe / floor → GAME_OVER│  │
│  └───────────────────────────────┘  │
│  ┌───────────────────────────────┐  │
│  │ GAME_OVER: show overlay       │  │
│  │   button → reset & PLAYING    │  │
│  └───────────────────────────────┘  │
└─────────────────────────────────────┘
       │
       ▼ (on new record)
┌─────────────┐
│ saveBestScore│  written to ESP32 flash
└─────────────┘
```

---

## 10. Tunable Constants

To change how the game feels, edit these values at the top of `main.cpp`:

| Constant    | Effect                          |
|-------------|---------------------------------|
| `GRAVITY`   | Higher = falls faster           |
| `FLAP_VEL`  | More negative = stronger flap   |
| `GAP_H`     | Larger = easier gaps            |
| `OBS_SPEED` | Higher = faster pipes         |
| `MAX_OBS`   | More pipes on screen            |
| `FRAME_MS`  | Lower = faster game loop        |
| `HUD_H`     | Taller score bar, shorter play area |

---

## 11. File Map

Everything lives in a single source file:

```
src/main.cpp
├── Includes & pin defines
├── Global state
├── Persistence (load/save best score)
├── Input helpers
├── Drawing (bird, pipes, HUD, title, game over)
├── Game logic (reset, updatePlaying)
├── setup()   — boot sequence
└── loop()    — frame loop & state machine
```

There are no separate modules; functions are grouped by responsibility and called in order from `setup()` and `loop()`.
