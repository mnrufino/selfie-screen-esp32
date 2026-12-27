// Placa ESP32-035 (ESP32-3248S035R): tela ST7796 320x480 e touch XPT2046.
// Pinos conferidos no esquema de fabrica da versao USB-C.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

constexpr int PIN_BOOT = 0;       // botao BOOT
constexpr int PIN_TOUCH_IRQ = 36; // fica em 0 quando a tela e tocada
constexpr int PIN_LED_R = 4;      // LED RGB: acende em nivel BAIXO
constexpr int PIN_LED_G = 17;
constexpr int PIN_LED_B = 16;

class Tela : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796 _panel;
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _luz;
  lgfx::Touch_XPT2046 _touch;

 public:
  Tela() {
    {
      auto c = _bus.config();
      c.spi_host = HSPI_HOST;
      c.spi_mode = 0;
      c.freq_write = 40000000;  // se ficar estavel, experimente 80000000
      c.freq_read = 16000000;
      c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = 14;
      c.pin_mosi = 13;
      c.pin_miso = 12;
      c.pin_dc = 2;
      _bus.config(c);
      _panel.setBus(&_bus);
    }
    {
      auto c = _panel.config();
      c.pin_cs = 15;
      c.pin_rst = -1;  // o reset da tela e ligado ao EN do ESP32
      c.pin_busy = -1;
      c.panel_width = 320;
      c.panel_height = 480;
      c.readable = false;
      c.invert = false;     // cores em negativo? troque para true
      c.rgb_order = false;  // vermelho e azul trocados? troque para true
      c.bus_shared = true;  // o touch usa o mesmo barramento
      _panel.config(c);
    }
    {
      auto c = _luz.config();
      c.pin_bl = 27;
      c.freq = 12000;
      c.pwm_channel = 7;
      _luz.config(c);
      _panel.setLight(&_luz);
    }
    {
      auto c = _touch.config();
      c.x_min = 200;
      c.x_max = 3900;
      c.y_min = 200;
      c.y_max = 3900;
      c.pin_int = PIN_TOUCH_IRQ;
      c.bus_shared = true;
      c.spi_host = HSPI_HOST;
      c.freq = 1000000;
      c.pin_sclk = 14;
      c.pin_mosi = 13;
      c.pin_miso = 12;
      c.pin_cs = 33;
      _touch.config(c);
      _panel.setTouch(&_touch);
    }
    setPanel(&_panel);
  }
};
