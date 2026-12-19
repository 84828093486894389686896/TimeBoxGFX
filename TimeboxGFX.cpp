#include "TimeboxGFX.h"
#include <string.h>

static const uint8_t PKT_START = 0xAA;
static const uint8_t PKT_END   = 0xBB;
enum : uint8_t { CMD_FRAME = 0, CMD_BRIGHTNESS = 1, CMD_POWER = 2, CMD_ORIENT = 4 };

TimeboxGFX::TimeboxGFX(HardwareSerial &port) : Adafruit_GFX(16, 16), _port(port) {
  memset(_fb, 0, sizeof(_fb));
}

void TimeboxGFX::begin() {
#if defined(ESP32)
  _port.begin(230400, SERIAL_8N1, -1, -1);
#else
  _port.begin(230400);
#endif
  startPanel();
}

#if defined(ESP32)
void TimeboxGFX::begin(int8_t txPin) {
  _port.begin(230400, SERIAL_8N1, -1, txPin);
  startPanel();
}
#endif

void TimeboxGFX::startPanel(uint8_t brightnessPercent) {
  delay(500);                                  // let the LED board finish booting
  setBrightness(brightnessPercent);
  setPower(true);
  setPanelOrientation(0);
  delay(50);
}

// ---------------------------------------------------------------------------------------------

void TimeboxGFX::expand565(uint16_t c, uint8_t &r, uint8_t &g, uint8_t &b) {
  const uint8_t r5 = (c >> 11) & 0x1F, g6 = (c >> 5) & 0x3F, b5 = c & 0x1F;
  r = (uint8_t)((r5 << 3) | (r5 >> 2));        // 0x1F -> 255, so white stays white
  g = (uint8_t)((g6 << 2) | (g6 >> 4));
  b = (uint8_t)((b5 << 3) | (b5 >> 2));
}

void TimeboxGFX::drawPixel(int16_t x, int16_t y, uint16_t color) {
  uint8_t r, g, b;
  expand565(color, r, g, b);
  drawPixelRGB(x, y, r, g, b);
}

void TimeboxGFX::drawPixelRGB(int16_t x, int16_t y, uint8_t r, uint8_t g, uint8_t b) {
  if (x < 0 || y < 0 || x >= _width || y >= _height) return;
  int16_t t;
  switch (getRotation()) {                     // same convention as Adafruit's own display drivers
    case 1: t = x; x = WIDTH - 1 - y; y = t; break;
    case 2: x = WIDTH - 1 - x; y = HEIGHT - 1 - y; break;
    case 3: t = x; x = y; y = HEIGHT - 1 - t; break;
    default: break;
  }
  uint8_t *p = &_fb[(x + 16 * y) * 3];
  p[0] = r; p[1] = g; p[2] = b;
}

void TimeboxGFX::fillScreen(uint16_t color) {
  uint8_t r, g, b;
  expand565(color, r, g, b);
  fillScreenRGB(r, g, b);
}

void TimeboxGFX::fillScreenRGB(uint8_t r, uint8_t g, uint8_t b) {
  for (uint16_t i = 0; i < 256; i++) { _fb[i * 3] = r; _fb[i * 3 + 1] = g; _fb[i * 3 + 2] = b; }
}

// ---------------------------------------------------------------------------------------------

void TimeboxGFX::setMaxColors(uint16_t n) {
  _maxColors = n < 8 ? 8 : (n > 256 ? 256 : n);
}

// Keep only the top (8 - shift) bits of a colour channel and spread them back over 8 bits (white stays white).
static uint8_t quantise(uint8_t v, uint8_t shift) {
  if (!shift) return v;
  const uint8_t keep = 8 - shift;
  const uint16_t hi = v >> shift;
  uint16_t out = hi;
  uint8_t have = keep;
  while (have < 8) { out = (uint16_t)((out << keep) | hi); have += keep; }
  return (uint8_t)(out >> (have - 8));
}

// Builds _pal / _idx from the picture, merging colours that become equal after dropping 'shift' low bits.
uint16_t TimeboxGFX::buildPalette(uint8_t shift) {
  static uint32_t keys[512];
  static int16_t  vals[512];
  for (int i = 0; i < 512; i++) vals[i] = -1;
  uint16_t n = 0;
  for (uint16_t p = 0; p < 256; p++) {
    const uint8_t r = quantise(_fb[p * 3], shift), g = quantise(_fb[p * 3 + 1], shift), b = quantise(_fb[p * 3 + 2], shift);
    const uint32_t key = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    uint16_t h = (uint16_t)((key * 2654435761u) >> 23) & 511;
    while (vals[h] >= 0 && keys[h] != key) h = (h + 1) & 511;
    if (vals[h] < 0) {
      keys[h] = key; vals[h] = (int16_t)n;
      _pal[n][0] = r; _pal[n][1] = g; _pal[n][2] = b;
      n++;
    }
    _idx[p] = (uint8_t)vals[h];
  }
  return n;
}

// ---------------------------------------------------------------------------------------------

// The LED board's UART receiver hands bytes to its parser in 32-byte blocks, so the last bytes of a packet
// are not delivered until the block fills. The original main board appends 31 zero bytes after every
// packet to push the end out; without them most frames are silently dropped. The panel ignores the zeros.
void TimeboxGFX::flush() {
  for (uint8_t i = 0; i < 31; i++) put(0);
  _port.write(_tx, _txLen);
  _lastBytes = _txLen;
  _txLen = 0;
}

void TimeboxGFX::sendByteCommand(uint8_t cmd, uint8_t value) {
  put(PKT_START); put(1); put(0); put(cmd); put(value); put(PKT_END);
  flush();
}

void TimeboxGFX::setBrightness(uint8_t percent) { sendByteCommand(CMD_BRIGHTNESS, percent > 100 ? 100 : percent); }
void TimeboxGFX::setPower(bool on)              { sendByteCommand(CMD_POWER, on ? 1 : 0); }
void TimeboxGFX::setPanelOrientation(uint8_t m) { sendByteCommand(CMD_ORIENT, m & 3); }

void TimeboxGFX::show() {
  uint8_t shift = 0;
  uint16_t n;
  for (;;) {
    n = buildPalette(shift);
    if (n <= _maxColors || shift == 7) break;
    shift++;
  }
  _lastPalette = n;
  if (n < 2) {                                 // the panel needs at least a 2-entry palette
    _pal[1][0] = _pal[1][1] = _pal[1][2] = 0;
    n = 2;
  }
  uint8_t bpp = 1;
  while ((1u << bpp) < n) bpp++;               // ceil(log2 n)

  const uint16_t frameLen = 7 + 3 * n + 32 * bpp;   // 256 indices * bpp bits / 8
  put(PKT_START); put(frameLen & 0xFF); put(frameLen >> 8); put(CMD_FRAME);
  put(PKT_START); put(frameLen & 0xFF); put(frameLen >> 8);
  put(0); put(0);                              // frame time (unused for stills)
  put(0);                                      // 0 = this frame carries its own palette
  put(n & 0xFF);                               // 256 colours are sent as 0
  for (uint16_t i = 0; i < n; i++) { put(_pal[i][0]); put(_pal[i][1]); put(_pal[i][2]); }

  uint8_t acc = 0, used = 0;                   // indices packed LSB first
  for (uint16_t p = 0; p < 256; p++) {
    const uint8_t v = _idx[p];
    for (uint8_t b = 0; b < bpp; b++) {
      acc |= (uint8_t)(((v >> b) & 1) << used);
      if (++used == 8) { put(acc); acc = 0; used = 0; }
    }
  }
  put(PKT_END);
  flush();
}