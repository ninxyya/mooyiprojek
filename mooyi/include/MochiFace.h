// MochiFace - non-blocking animated face player for Robot Dasai Mochi
// Decodes RLE-compressed 128x64 1bpp bitmaps from mochi_assets.h and
// drives them onto an Adafruit_GFX-compatible display.
#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "mochi_assets/mochi_assets.h"

class MochiFace {
public:
  // Pakai Adafruit_SSD1306* (bukan Adafruit_GFX*) karena butuh .display()
  // buat push buffer ke layar. Ganti tipe ini kalau pindah driver OLED lain
  // (mis. Adafruit_SH110X) yang juga punya method display().
  explicit MochiFace(Adafruit_SSD1306* display) : _disp(display) {}

  // Mulai mainkan animasi by name (mis. "sleepy", "love", "headlights").
  // repeat=true -> muter terus. fps=0 -> pakai default (12fps).
  bool play(const char* name, bool repeat = true, uint8_t fps = 12) {
    int idx = findAnim(name);
    if (idx < 0) return false;
    _anim = idx;
    _repeat = repeat;
    _frameDelayMs = 1000 / (fps ? fps : 12);
    _frame = 0;
    _lastStep = millis();
    _playing = true;
    _finished = false;
    renderCurrentFrame();
    return true;
  }

  void stop() { _playing = false; }
  bool isPlaying() const { return _playing; }
  bool justFinished() { bool f = _finished; _finished = false; return f; }
  const char* currentName() const {
    return _anim >= 0 ? MOCHI_ANIMATIONS[_anim].name : "";
  }

  // Panggil tiap loop() utama. Non-blocking, pakai millis().
  void update() {
    if (!_playing || _anim < 0) return;
    uint32_t now = millis();
    if (now - _lastStep < _frameDelayMs) return;
    _lastStep = now;

    MochiAnim anim = MOCHI_ANIMATIONS[_anim]; // struct kecil, aman disalin dari PROGMEM utk ESP32
    _frame++;
    if (_frame >= anim.frameCount) {
      if (_repeat) {
        _frame = 0;
      } else {
        _frame = anim.frameCount - 1;
        _playing = false;
        _finished = true;
        return;
      }
    }
    renderCurrentFrame();
  }

  // Gambar buffer bitmap saat ini ke display tanpa advance frame (dipakai internal / debug)
  void renderCurrentFrame() {
    if (_anim < 0) return;
    MochiAnim anim = MOCHI_ANIMATIONS[_anim];
    const uint8_t* frameData = (const uint8_t*)pgm_read_ptr(&anim.frames[_frame]);
    uint16_t len = pgm_read_word(&anim.lengths[_frame]);
    bool raw = pgm_read_byte(&anim.isRaw[_frame]);
    decodeFrame(frameData, len, raw);
    _disp->clearDisplay();
    _disp->drawBitmap(0, 0, _buf, MOCHI_BMP_W, MOCHI_BMP_H, 1, 0);
    _disp->display();
  }

  int findAnim(const char* name) {
    for (uint16_t i = 0; i < MOCHI_ANIMATIONS_COUNT; i++) {
      // 'name' pointer disimpan sbg const char* biasa (ESP32 flash memory-mapped,
      // jadi strcmp_P/strcmp keduanya aman; pakai strcmp_P utk konsistensi platform AVR juga)
      if (strcmp_P(name, (PGM_P)pgm_read_ptr(&MOCHI_ANIMATIONS[i].name)) == 0) return i;
    }
    return -1;
  }

private:
  Adafruit_SSD1306* _disp;
  int _anim = -1;
  bool _repeat = true;
  bool _playing = false;
  bool _finished = false;
  uint16_t _frame = 0;
  uint16_t _frameDelayMs = 83; // ~12fps
  uint32_t _lastStep = 0;
  uint8_t _buf[MOCHI_BMP_RAW_SIZE]; // 1024 byte scratch buffer, 1 frame decoded

  // RLE format: pasangan [count,value] berulang. Kalau isRaw=true, data udah
  // mentah 1bpp packed (dipakai kalau RLE ternyata lebih besar dari raw).
  void decodeFrame(const uint8_t* data, uint16_t len, bool raw) {
    if (raw) {
      for (uint16_t i = 0; i < len && i < MOCHI_BMP_RAW_SIZE; i++) {
        _buf[i] = pgm_read_byte(data + i);
      }
      return;
    }
    uint16_t out = 0;
    for (uint16_t i = 0; i + 1 < len && out < MOCHI_BMP_RAW_SIZE; i += 2) {
      uint8_t cnt = pgm_read_byte(data + i);
      uint8_t val = pgm_read_byte(data + i + 1);
      for (uint8_t c = 0; c < cnt && out < MOCHI_BMP_RAW_SIZE; c++) {
        _buf[out++] = val;
      }
    }
  }
};
