#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
// #include <lvgl.h>

#define TFT_CS    10
#define TFT_DC     9
#define TFT_RST    8

#define TFT_MOSI  11
#define TFT_SCLK  12

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// static lv_disp_draw_buf_t draw_buf;
// static lv_color_t buf[128 * 20];  // 20 rows buffer

// LVGL flush callback
// void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
//   uint16_t w = area->x2 - area->x1 + 1;
//   uint16_t h = area->y2 - area->y1 + 1;

//   tft.startWrite();
//   tft.setAddrWindow(area->x1, area->y1, w, h);

//   for(uint16_t y = 0; y < h; y++) {
//     for(uint16_t x = 0; x < w; x++) {
//       tft.pushColor(color_p->full);
//       color_p++;
//     }
//   }

//   tft.endWrite();
//   lv_disp_flush_ready(disp);
// }

void setup() {

  Serial.begin(115200);

  // Start SPI with custom pins
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);

  // Optional: lower SPI speed for breadboard stability
  SPI.setFrequency(20000000);

  // tft.initR(INITR_BLUE_TAB);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);
  tft.fillScreen(ST77XX_BLACK);

  tft.setTextColor(ST77XX_GREEN);
  tft.setTextSize(1);
  tft.setCursor(10, 20);
  tft.println("S3 Working!");
}

void loop() {
}