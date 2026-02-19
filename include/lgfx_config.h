// #pragma once
// #include <LovyanGFX.hpp>

// class LGFX : public lgfx::LGFX_Device {
//     lgfx::Panel_ST7735S _panel_instance;
//     lgfx::Bus_SPI       _bus_instance;
//     lgfx::Light_PWM     _light_instance;

// public:
//     LGFX(void) {
//         // ── SPI Bus ──────────────────────────────────────────
//         {
//             auto cfg = _bus_instance.config();
//             cfg.spi_host   = SPI3_HOST;  // VSPI or HSPI
//             cfg.spi_mode   = 0;
//             cfg.freq_write = 40000000;
//             cfg.freq_read  = 16000000;
//             cfg.spi_3wire  = false;
//             cfg.use_lock   = true;
//             cfg.dma_channel= SPI_DMA_CH_AUTO;

//             // ── Change pins to match your wiring ──
//             cfg.pin_sclk = 12;  // SCK
//             cfg.pin_mosi = 11;  // MOSI (SDA)
//             cfg.pin_miso = -1;  // MISO (optional)
//             cfg.pin_dc   = 9;   // DC / RS
//             _bus_instance.config(cfg);
//             _panel_instance.setBus(&_bus_instance);
//         }

//         // ── Panel ─────────────────────────────────────────────
//         {
//             auto cfg = _panel_instance.config();
//             cfg.pin_cs   = 10;   // CS
//             cfg.pin_rst  = 8;   // RST
//             cfg.pin_busy = -1;

//             // Common ST7735 128x160 (Green Tab / Red Tab)
//             cfg.panel_width  = 128;
//             cfg.panel_height = 160;
//             cfg.offset_x     = 0;   // adjust if display is off-center
//             cfg.offset_y     = 0;
//             cfg.offset_rotation = 0;
//             cfg.dummy_read_pixel = 8;
//             cfg.dummy_read_bits  = 1;
//             cfg.readable     = false;
//             cfg.invert       = false;
//             cfg.rgb_order    = false;
//             cfg.dlen_16bit   = false;
//             cfg.bus_shared   = false;
//             _panel_instance.config(cfg);
//         }

//         // ── Backlight ─────────────────────────────────────────
//         {
//             auto cfg = _light_instance.config();
//             cfg.pin_bl      = 32;   // BL pin (-1 if hardwired to 3.3V)
//             cfg.invert      = false;
//             cfg.freq        = 44100;
//             cfg.pwm_channel = 7;
//             _light_instance.config(cfg);
//             _panel_instance.setLight(&_light_instance);
//         }

//         setPanel(&_panel_instance);
//     }
// };


#pragma once
#include <LovyanGFX.hpp>

class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_ST7735S _panel;
  lgfx::Bus_SPI _bus;

public:
  LGFX(void)
  {
    // ===== SPI Bus Config =====
    {
      auto cfg = _bus.config();

      cfg.spi_host = SPI2_HOST;   // ESP32-S3 SPI
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;  // 40MHz
      cfg.freq_read  = 16000000;

      cfg.pin_sclk = 12;
      cfg.pin_mosi = 11;
      cfg.pin_miso = -1;
      cfg.pin_dc   = 9;

      _bus.config(cfg);
      _panel.setBus(&_bus);
    }

    // ===== Panel Config =====
    {
      auto cfg = _panel.config();

      cfg.pin_cs  = 10;
      cfg.pin_rst = 8;

      cfg.panel_width  = 128;
      cfg.panel_height = 160;

      cfg.memory_width  = 128;
      cfg.memory_height = 160;

      cfg.offset_x = 0;
      cfg.offset_y = 0;

      cfg.invert = true;     // Common for ST7735
    //   cfg.rgb_order = false; // Adjust if colors wrong

      _panel.config(cfg);
    }

    setPanel(&_panel);
  }
};