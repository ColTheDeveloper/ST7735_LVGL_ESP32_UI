#pragma once
#include <LovyanGFX.hpp>

class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_ST7735 _panel;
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