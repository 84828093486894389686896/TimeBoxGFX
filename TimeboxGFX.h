/*
  TimeboxGFX - Adafruit_GFX driver for the Divoom Timebox 16x16 LED board

  Wiring: board TX pin -> the LED board's data pin (its UART RX), GND -> GND. The panel is a 3.3 V part,
  so use a 3.3 V board (ESP32, RP2040, ...) or a level shifter. The panel never talks back.

  Typical use:
      TimeboxGFX display(Serial1);
      display.begin(13);              // ESP32: TX on GPIO 13 (other boards: display.begin();)
      display.fillScreen(0);
      display.setCursor(0, 4);
      display.print("Hi");
      display.show();                 // nothing appears until show() is called

  Colours are Adafruit_GFX 16-bit RGB565 values (display.color565(r,g,b)); drawPixelRGB() takes 8-bit RGB.
  The panel receives an image as a palette plus indices, so show() builds an exact palette from the
  colours actually on screen (at most 256, always lossless unless you call setMaxColors()).
  Frame size grows with the number of colours (about 225 bytes for 16 colours, 1070 bytes for 256), which
  limits the frame rate: roughly 40 fps at 16 colours, 20 fps at 256 colours.

  Needs about 2 KB of RAM: use an ESP32, RP2040, SAMD, STM32, Teensy... (not an Arduino Uno).
*/
#pragma once

#include <Adafruit_GFX.h>
#include <Arduino.h>

class TimeboxGFX : public Adafruit_GFX {
 public:
  explicit TimeboxGFX(HardwareSerial &port = Serial1);

  // Opens the UART (230400 baud, TX only) and switches the panel on.
  void begin();
#if defined(ESP32)
  void begin(int8_t txPin);                 // ESP32: choose the TX pin
#endif
  // Use this instead of begin() if you already opened the serial port yourself.
  void startPanel(uint8_t brightnessPercent = 40);

  // ---- Adafruit_GFX interface ----
  void drawPixel(int16_t x, int16_t y, uint16_t color) override;
  void fillScreen(uint16_t color) override;

  // ---- extras ----
  void drawPixelRGB(int16_t x, int16_t y, uint8_t r, uint8_t g, uint8_t b);   // 8-bit colour
  void fillScreenRGB(uint8_t r, uint8_t g, uint8_t b);
  void show();                              // send the current picture to the panel

  void setBrightness(uint8_t percent);      // 0..100 (0 = off), the panel has 9 steps
  void setPower(bool on);
  void setPanelOrientation(uint8_t mode);   // 0..3, rotates the picture inside the panel (setRotation() is free)
  void setMaxColors(uint16_t n);            // 8..256 (default 256 = exact). Fewer = smaller, faster frames.

  uint16_t lastPaletteSize() const { return _lastPalette; }
  uint16_t lastFrameBytes() const { return _lastBytes; }
    static uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
  return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

  static void expand565(uint16_t c, uint8_t &r, uint8_t &g, uint8_t &b);

 private:
  HardwareSerial &_port;
  uint8_t  _fb[16 * 16 * 3];                // RGB888 picture, row-major
  uint8_t  _tx[1100];                       // one packet: at most 1036 + 5 bytes, plus 31 padding bytes
  uint16_t _txLen = 0;
  uint16_t _maxColors = 256;
  uint16_t _lastPalette = 0, _lastBytes = 0;
  uint8_t  _pal[256][3];
  uint8_t  _idx[256];

  inline void put(uint8_t b) { _tx[_txLen++] = b; }
  void flush();
  void sendByteCommand(uint8_t cmd, uint8_t value);
  uint16_t buildPalette(uint8_t shift);
};
