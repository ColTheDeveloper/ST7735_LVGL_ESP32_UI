// #include <Arduino.h>
// #include <SPI.h>
// #include <Adafruit_GFX.h>
// #include <Adafruit_ST7735.h>
// #include <lvgl.h>
// // #include "lv_st7735.h"

// /* ---------------- PINS ---------------- */
// #define TFT_CS    10
// #define TFT_DC     9
// #define TFT_RST    8
// #define TFT_MOSI  11
// #define TFT_SCLK  12

// /* --------------- DISPLAY -------------- */
// Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// /* --------------- LVGL BUFFER ---------- */
// static lv_color_t buf[128 * 20];  // 20 lines buffer

// /* --------------- FLUSH CALLBACK ------- */
// static void my_flush_cb(lv_display_t * disp,
//                         const lv_area_t * area,
//                         uint8_t * px_map)
// {
//     uint16_t w = area->x2 - area->x1 + 1;
//     uint16_t h = area->y2 - area->y1 + 1;
//     uint32_t size = w * h;

//     tft.startWrite();
//     tft.setAddrWindow(area->x1, area->y1, w, h);

//     // Cast pixel map to uint16_t pointer (RGB565 format)
//     uint16_t * color_p = (uint16_t *)px_map;

//     for (uint32_t i = 0; i < w * h; i++) {
//         tft.pushColor(color_p[i]);
//     }

//     tft.endWrite();

//     // Inform LVGL that flushing is done
//     lv_display_flush_ready(disp);
// }

// /* --------------- SETUP ---------------- */
// void setup()
// {
//     Serial.begin(9600);

//     SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
//     SPI.setFrequency(20000000);  // 20MHz stable for breadboard

//     tft.initR(INITR_BLACKTAB);
//     tft.setRotation(0);
//     tft.fillScreen(ST77XX_WHITE);
//     tft.setTextColor(ST77XX_RED);
//     tft.setTextSize(1);
//     tft.setCursor(0, 0);
//     tft.println("Initializing LVGL...");

//     /* Init LVGL */
//     lv_init();
//     Serial.println("LVGL initialized");

//     /* Create display (LVGL v9 API) */
//     lv_display_t * disp = lv_display_create(128, 160);

//     static uint8_t buf[128 * 160 / 10 * 2];
//     lv_display_set_buffers(disp, buf, NULL,sizeof(buf), LV_DISPLAY_RENDER_MODE_PARTIAL);

//     /* This callback will display the rendered image */
//     lv_display_set_flush_cb(disp, my_flush_cb);

//     /* Create widgets */
//     lv_obj_t * label = lv_label_create(lv_screen_active());
//     lv_label_set_text(label, "Hello LVGL!");
//     lv_obj_center(label);
// }

// /* --------------- LOOP ---------------- */
// void loop()
// {
//     lv_timer_handler();
//     delay(5);
// }


// #include <Arduino.h>
// #include <lvgl.h>
// #include <LovyanGFX.hpp>

// // ======== PIN CONFIG ========
// #define TFT_MOSI 11
// #define TFT_SCLK 12
// #define TFT_CS   10
// #define TFT_DC   9
// #define TFT_RST  8

// #define TFT_WIDTH  128
// #define TFT_HEIGHT 160

// // ======== LovyanGFX Setup ========
// class LGFX : public lgfx::LGFX_Device
// {
//   lgfx::Panel_ST7735 _panel;
//   lgfx::Bus_SPI _bus;

// public:
//   LGFX()
//   {
//     // SPI Bus config
//     {
//       auto cfg = _bus.config();
//       cfg.spi_host = SPI2_HOST;
//       cfg.spi_mode = 0;
//       cfg.freq_write = 40000000;
//       cfg.pin_sclk = TFT_SCLK;
//       cfg.pin_mosi = TFT_MOSI;
//       cfg.pin_miso = -1;
//       cfg.pin_dc   = TFT_DC;
//       _bus.config(cfg);
//       _panel.setBus(&_bus);
//     }

//     // Panel config
//     {
//       auto cfg = _panel.config();
//       cfg.pin_cs  = TFT_CS;
//       cfg.pin_rst = TFT_RST;
//       cfg.panel_width  = TFT_WIDTH;
//       cfg.panel_height = TFT_HEIGHT;
//       cfg.memory_width  = TFT_WIDTH;
//       cfg.memory_height = TFT_HEIGHT;
//       cfg.offset_x = 0;
//       cfg.offset_y = 0;
//       _panel.config(cfg);
//     }

//     setPanel(&_panel);
//   }
// };

// LGFX tft;

// // ======== LVGL Globals ========
// static lv_display_t* display;
// static lv_color_t* buf1;
// static lv_color_t* buf2;

// // ======== Flush Callback ========
// static void my_flush(lv_display_t* disp,
//                      const lv_area_t* area,
//                      uint8_t* px_map)
// {
//   uint32_t w = area->x2 - area->x1 + 1;
//   uint32_t h = area->y2 - area->y1 + 1;

//   tft.startWrite();
//   tft.setAddrWindow(area->x1, area->y1, w, h);
//   tft.writePixels((lgfx::rgb565_t*)px_map, w * h);
//   tft.endWrite();

//   lv_display_flush_ready(disp);
// }

// void setup()
// {
//   Serial.begin(115200);

//   // Init display
//   tft.init();
//   tft.setRotation(0);
//   tft.setTextColor(lgfx::color565(255, 0, 0));
//   tft.fillScreen(lgfx::color565(255, 255, 255));
//   tft.setCursor(0, 0);
//   tft.println("Initializing LVGL...");

//   // Init LVGL
//   lv_init();

//   display = lv_display_create(TFT_WIDTH, TFT_HEIGHT);

//   size_t buffer_size = TFT_WIDTH * 20;

//   buf1 = (lv_color_t*)heap_caps_malloc(
//       buffer_size * sizeof(lv_color_t),
//       MALLOC_CAP_DMA);

//   buf2 = (lv_color_t*)heap_caps_malloc(
//       buffer_size * sizeof(lv_color_t),
//       MALLOC_CAP_DMA);

//   lv_display_set_buffers(display,
//                          buf1,
//                          buf2,
//                          buffer_size * sizeof(lv_color_t),
//                          LV_DISPLAY_RENDER_MODE_PARTIAL);

//   lv_display_set_flush_cb(display, my_flush);

//   // ======== Simple UI ========
//   lv_obj_t* label = lv_label_create(lv_scr_act());
//   lv_label_set_text(label, "Hello LVGL 9");
//   lv_obj_center(label);
// }

// void loop()
// {
//   lv_timer_handler();
//   delay(5);
// }


// #include <Arduino.h>
// #include "lgfx_config.h"

// LGFX display;

// void drawColorBars() {
//     int barW = display.width() / 7;
//     const uint32_t colors[] = {
//         0xFF0000, // Red
//         0xFF7F00, // Orange
//         0xFFFF00, // Yellow
//         0x00FF00, // Green
//         0x0000FF, // Blue
//         0x4B0082, // Indigo
//         0xEE82EE  // Violet
//     };
//     for (int i = 0; i < 7; i++) {
//         display.fillRect(i * barW, 0, barW, display.height(), display.color888(
//             (colors[i] >> 16) & 0xFF,
//             (colors[i] >> 8)  & 0xFF,
//              colors[i]        & 0xFF
//         ));
//     }
// }

// void drawCrosshair() {
//     int cx = display.width()  / 2;
//     int cy = display.height() / 2;
//     display.drawLine(0,  cy, display.width(),  cy, TFT_WHITE);
//     display.drawLine(cx,  0, cx, display.height(), TFT_WHITE);
//     display.drawCircle(cx, cy, 20, TFT_WHITE);
// }

// void drawTextInfo() {
//     display.setTextColor(TFT_WHITE, TFT_BLACK);
//     display.setTextSize(1);
//     display.setCursor(4, 4);
//     display.printf("W:%d H:%d", display.width(), display.height());
// }

// void setup() {
//     Serial.begin(115200);
//     delay(500);
//     Serial.println("Booting...");

//     display.init();
//     Serial.println("Display init done.");

//     display.setRotation(0);
//     display.setBrightness(128); // 0-255

//     // ── Test 1: Fill screen red ───────────────────────────────
//     Serial.println("Test 1: Red fill");
//     display.fillScreen(TFT_RED);
//     delay(1000);

//     // ── Test 2: Fill screen green ─────────────────────────────
//     Serial.println("Test 2: Green fill");
//     display.fillScreen(TFT_GREEN);
//     delay(1000);

//     // ── Test 3: Fill screen blue ──────────────────────────────
//     Serial.println("Test 3: Blue fill");
//     display.fillScreen(TFT_BLUE);
//     delay(1000);

//     // ── Test 4: Color bars ────────────────────────────────────
//     Serial.println("Test 4: Color bars");
//     drawColorBars();
//     delay(2000);

//     // ── Test 5: Black + crosshair ─────────────────────────────
//     Serial.println("Test 5: Crosshair");
//     display.fillScreen(TFT_BLACK);
//     drawCrosshair();
//     delay(2000);

//     // ── Test 6: Shapes ───────────────────────────────────────
//     Serial.println("Test 6: Shapes");
//     display.fillScreen(TFT_BLACK);
//     display.fillRect  (10,  10, 40, 25, TFT_RED);
//     display.drawRect  (10,  10, 40, 25, TFT_WHITE);
//     display.fillCircle(90,  22, 15, TFT_BLUE);
//     display.fillTriangle(30, 80, 60, 50, 90, 80, TFT_GREEN);
//     display.drawRoundRect(10, 100, 108, 40, 8, TFT_YELLOW);
//     delay(2000);

//     // ── Test 7: Text ──────────────────────────────────────────
//     Serial.println("Test 7: Text");
//     display.fillScreen(TFT_BLACK);
//     display.setTextColor(TFT_WHITE);
//     display.setTextSize(1);
//     display.setCursor(0, 0);
//     display.println("LovyanGFX OK!");
//     display.setTextColor(TFT_YELLOW);
//     display.setTextSize(2);
//     display.println("ESP32-S3");
//     display.setTextColor(TFT_CYAN);
//     display.setTextSize(1);
//     display.println("ST7735 128x160");
//     display.println("Rotation: 0");
//     drawTextInfo();

//     Serial.println("All tests done!");
// }

// void loop() {
//     // Cycle through rotations every 3 seconds
//     static uint8_t rot = 0;
//     static uint32_t lastMs = 0;

//     if (millis() - lastMs > 3000) {
//         lastMs = millis();
//         rot = (rot + 1) % 4;
//         display.setRotation(rot);
//         display.fillScreen(TFT_BLACK);
//         display.setTextColor(TFT_WHITE);
//         display.setTextSize(1);
//         display.setCursor(4, 4);
//         display.printf("Rotation: %d", rot);
//         display.setCursor(4, 16);
//         display.printf("W:%d H:%d", display.width(), display.height());
//         drawCrosshair();
//         Serial.printf("Rotation: %d  W:%d  H:%d\n", rot, display.width(), display.height());
//     }
// }




#include <Arduino.h>
#include <lvgl.h>
#include "lgfx_config.h"

// ── Display instance ─────────────────────────────────────────
LGFX display;

// ── Screen size ───────────────────────────────────────────────
static const uint32_t SCREEN_W = 128;
static const uint32_t SCREEN_H = 160;

// ── LVGL draw buffers (double buffering) ─────────────────────
static lv_color_t buf1[SCREEN_W * 20];
static lv_color_t buf2[SCREEN_W * 20];

// ─────────────────────────────────────────────────────────────
// LVGL flush callback
// Called by LVGL when a screen area is ready to be sent to display
// ─────────────────────────────────────────────────────────────
static void lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;

    display.startWrite();
    display.setAddrWindow(area->x1, area->y1, w, h);
    display.writePixels((lgfx::rgb565_t*)px_map, w * h);
    display.endWrite();

    lv_display_flush_ready(disp);
}

// ─────────────────────────────────────────────────────────────
// UI
// ─────────────────────────────────────────────────────────────
static lv_obj_t *label_count;
static uint32_t  btn_count = 0;

static void btn_cb(lv_event_t *e) {
    btn_count++;
    lv_label_set_text_fmt(label_count, "Pressed: %lu", btn_count);
}

void build_ui(void) {
    lv_obj_t *scr = lv_scr_act();

    // Dark background
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x1a1a2e), LV_PART_MAIN);

    // ── Title ─────────────────────────────────────────────────
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "LVGL v9\nESP32-S3");
    lv_obj_set_style_text_color(title, lv_color_hex(0x00d4ff), LV_PART_MAIN);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    // ── Arc ───────────────────────────────────────────────────
    // lv_obj_t *arc = lv_arc_create(scr);
    // lv_obj_set_size(arc, 80, 80);
    // lv_arc_set_range(arc, 0, 100);
    // lv_arc_set_value(arc, 75);
    // lv_obj_set_style_arc_color(arc, lv_color_hex(0x00d4ff), LV_PART_INDICATOR);
    // lv_obj_align(arc, LV_ALIGN_CENTER, 0, -10);

    // ── Counter label ─────────────────────────────────────────
    label_count = lv_label_create(scr);
    lv_label_set_text(label_count, "Pressed: 0");
    lv_obj_set_style_text_color(label_count, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_align(label_count, LV_ALIGN_BOTTOM_MID, 0, -45);

    // ── Button ────────────────────────────────────────────────
    lv_obj_t *btn = lv_btn_create(scr);
    lv_obj_set_size(btn, 110, 32);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -8);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x00d4ff), LV_PART_MAIN);
    lv_obj_add_event_cb(btn, btn_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *btn_lbl = lv_label_create(btn);
    lv_label_set_text(btn_lbl, "CLICK ME");
    lv_obj_set_style_text_color(btn_lbl, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_center(btn_lbl);
}

// ─────────────────────────────────────────────────────────────
// Setup
// ─────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("Booting...");

    // 1. Init display first
    display.init();
    display.setRotation(2);
    display.setBrightness(200);
    display.fillScreen(TFT_BLACK);
    Serial.println("Display OK");

    // 2. Init LVGL
    lv_init();
    Serial.println("LVGL init OK");

    // 3. Create LVGL display driver
    lv_display_t *disp = lv_display_create(SCREEN_W, SCREEN_H);
    lv_display_set_buffers(disp, buf1, buf2, sizeof(buf1), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, lvgl_flush_cb);
    Serial.println("LVGL display driver OK");

    // 4. Build UI
    build_ui();
    Serial.println("UI built. Running...");
}

// ─────────────────────────────────────────────────────────────
// Loop
// ─────────────────────────────────────────────────────────────
void loop() {
    lv_timer_handler();
    delay(5);
}