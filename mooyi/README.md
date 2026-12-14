# Robot Dasai Mochi - Firmware

Base firmware buat robot wajah OLED "mochi", dari 1680 frame BMP (30 kategori
ekspresi) yang dikonversi jadi bitmap 1bpp + RLE-compressed, siap ditanam ke
flash ESP32.

## Struktur project

```
MochiRobot/
├── platformio.ini              # env esp32dev & esp32c3
├── src/
│   └── main.cpp                 # firmware utama (state machine mood, dst)
├── include/
│   ├── MochiFace.h               # player animasi non-blocking (decode RLE + draw)
│   └── mochi_assets/
│       ├── mochi_assets.h        # index master: MOCHI_ANIMATIONS[] + metadata
│       └── anim_<kategori>.h     # 1 file per kategori (30 file), berisi data bitmap
```

## Ukuran asset

- 1680 frame, 128x64 1bpp, dikompres RLE per-frame (fallback ke raw kalau RLE
  ternyata lebih besar).
- Total flash: **~788 KB** (dari 1.68 MB kalau disimpan mentah).
- Kategori: angry, cookie, crying, dasai, default, distracted, glitch,
  headlights, laugh, look_down, look_left, look_right, love, music, police,
  pong, rainbow, raspberry, revs, sakura, shrink, sleepy, smile, smirk,
  sneeze, squint, stars, turbo, upside_down, uwu.

## Cara pakai

```cpp
#include "MochiFace.h"
MochiFace face(&display);   // display = Adafruit_SSD1306*

face.play("sleepy");        // loop terus, 12fps default
face.play("love", false, 15); // main sekali, 15fps

void loop() {
  face.update();             // panggil tiap loop, non-blocking (millis-based)
}
```

`main.cpp` sudah nyediain pola dasar:
- `moodUpdate()` - milih ekspresi idle random dari `IDLE_POOL[]`
- `reactWith(name)` - trigger ekspresi spontan (dipanggil dari tombol/sensor/WiFi)
- `inputUpdate() / motionUpdate() / netUpdate()` - placeholder buat dikembangin
  (tombol, sensor, motor/servo, WiFi/BLE remote)

## Build

```
pio run -e esp32dev -t upload      # ESP32 biasa
pio run -e esp32c3 -t upload       # ESP32-C3 (kayak Pocket Puter)
```

Wiring default: OLED SSD1306 128x64 via I2C (SDA/SCL default board). Kalau
custom pin (mis. ESP32-C3 devkit), isi `I2C_SDA`/`I2C_SCL` di `main.cpp`.

## Pengembangan ke depan (sudah disiapin slot-nya)

- **Motor/servo** → isi `motionSetup()` / `motionUpdate()` di `main.cpp`
- **Sensor** (IMU, mic, jarak, dst) → `inputUpdate()`, panggil `reactWith(...)`
- **WiFi/BLE remote** → `netSetup()` / `netUpdate()`, panggil `reactWith(...)`
  dari command yang masuk
- **Tambah ekspresi baru** → taruh BMP 128x64 baru dgn pola nama
  `namakategori_NNN.bmp`, generate ulang header pakai script yang sama
  (`gen_assets.py`, minta lagi kalau perlu)

## Catatan teknis

- Format bitmap: 128x64, 1 bit per pixel, row-major, MSB-first — kompatibel
  langsung sama `Adafruit_GFX::drawBitmap()`.
- RLE format: pasangan byte `[count, value]` berulang (sama pola kayak
  `kompres.py` awal, tapi dijalanin di atas data yang udah di-pack 1bpp,
  bukan RGB mentah — makanya bisa 2x lebih hemat lagi).
- Semua array dideklarasi `PROGMEM`, dibaca pakai `pgm_read_*` di
  `MochiFace.h` — aman dipindah ke board AVR kalau suatu saat perlu,
  meski target utama sekarang ESP32.
