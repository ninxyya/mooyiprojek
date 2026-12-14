// AUTO-GENERATED master asset index. Do not edit by hand.
#pragma once
#include <Arduino.h>
#include "anim_angry.h"
#include "anim_cookie.h"
#include "anim_crying.h"
#include "anim_dasai.h"
#include "anim_default.h"
#include "anim_distracted.h"
#include "anim_glitch.h"
#include "anim_headlights.h"
#include "anim_laugh.h"
#include "anim_look_down.h"
#include "anim_look_left.h"
#include "anim_look_right.h"
#include "anim_love.h"
#include "anim_music.h"
#include "anim_police.h"
#include "anim_pong.h"
#include "anim_rainbow.h"
#include "anim_raspberry.h"
#include "anim_revs.h"
#include "anim_sakura.h"
#include "anim_shrink.h"
#include "anim_sleepy.h"
#include "anim_smile.h"
#include "anim_smirk.h"
#include "anim_sneeze.h"
#include "anim_squint.h"
#include "anim_stars.h"
#include "anim_turbo.h"
#include "anim_upside_down.h"
#include "anim_uwu.h"

struct MochiAnim {
  const char* name;
  const uint8_t* const* frames;   // RLE-encoded frame data (PROGMEM pointers)
  const uint16_t* lengths;         // encoded length of each frame
  const bool* isRaw;                // true = stored raw (RLE was bigger), false = RLE-encoded
  uint16_t frameCount;
};

const MochiAnim MOCHI_ANIMATIONS[] PROGMEM = {
  { "angry", ANGRY_FRAMES, ANGRY_LENGTHS, ANGRY_ISRAW, 34 },
  { "cookie", COOKIE_FRAMES, COOKIE_LENGTHS, COOKIE_ISRAW, 81 },
  { "crying", CRYING_FRAMES, CRYING_LENGTHS, CRYING_ISRAW, 46 },
  { "dasai", DASAI_FRAMES, DASAI_LENGTHS, DASAI_ISRAW, 52 },
  { "default", DEFAULT_FRAMES, DEFAULT_LENGTHS, DEFAULT_ISRAW, 16 },
  { "distracted", DISTRACTED_FRAMES, DISTRACTED_LENGTHS, DISTRACTED_ISRAW, 87 },
  { "glitch", GLITCH_FRAMES, GLITCH_LENGTHS, GLITCH_ISRAW, 47 },
  { "headlights", HEADLIGHTS_FRAMES, HEADLIGHTS_LENGTHS, HEADLIGHTS_ISRAW, 156 },
  { "laugh", LAUGH_FRAMES, LAUGH_LENGTHS, LAUGH_ISRAW, 29 },
  { "look_down", LOOK_DOWN_FRAMES, LOOK_DOWN_LENGTHS, LOOK_DOWN_ISRAW, 29 },
  { "look_left", LOOK_LEFT_FRAMES, LOOK_LEFT_LENGTHS, LOOK_LEFT_ISRAW, 25 },
  { "look_right", LOOK_RIGHT_FRAMES, LOOK_RIGHT_LENGTHS, LOOK_RIGHT_ISRAW, 24 },
  { "love", LOVE_FRAMES, LOVE_LENGTHS, LOVE_ISRAW, 50 },
  { "music", MUSIC_FRAMES, MUSIC_LENGTHS, MUSIC_ISRAW, 66 },
  { "police", POLICE_FRAMES, POLICE_LENGTHS, POLICE_ISRAW, 48 },
  { "pong", PONG_FRAMES, PONG_LENGTHS, PONG_ISRAW, 104 },
  { "rainbow", RAINBOW_FRAMES, RAINBOW_LENGTHS, RAINBOW_ISRAW, 72 },
  { "raspberry", RASPBERRY_FRAMES, RASPBERRY_LENGTHS, RASPBERRY_ISRAW, 44 },
  { "revs", REVS_FRAMES, REVS_LENGTHS, REVS_ISRAW, 99 },
  { "sakura", SAKURA_FRAMES, SAKURA_LENGTHS, SAKURA_ISRAW, 59 },
  { "shrink", SHRINK_FRAMES, SHRINK_LENGTHS, SHRINK_ISRAW, 21 },
  { "sleepy", SLEEPY_FRAMES, SLEEPY_LENGTHS, SLEEPY_ISRAW, 84 },
  { "smile", SMILE_FRAMES, SMILE_LENGTHS, SMILE_ISRAW, 33 },
  { "smirk", SMIRK_FRAMES, SMIRK_LENGTHS, SMIRK_ISRAW, 61 },
  { "sneeze", SNEEZE_FRAMES, SNEEZE_LENGTHS, SNEEZE_ISRAW, 42 },
  { "squint", SQUINT_FRAMES, SQUINT_LENGTHS, SQUINT_ISRAW, 35 },
  { "stars", STARS_FRAMES, STARS_LENGTHS, STARS_ISRAW, 74 },
  { "turbo", TURBO_FRAMES, TURBO_LENGTHS, TURBO_ISRAW, 74 },
  { "upside_down", UPSIDE_DOWN_FRAMES, UPSIDE_DOWN_LENGTHS, UPSIDE_DOWN_ISRAW, 50 },
  { "uwu", UWU_FRAMES, UWU_LENGTHS, UWU_ISRAW, 38 },
};
const uint16_t MOCHI_ANIMATIONS_COUNT = 30;

// Bitmap format: 128x64, 1bpp, row-major, MSB-first (Adafruit_GFX drawBitmap compatible)
#define MOCHI_BMP_W 128
#define MOCHI_BMP_H 64
#define MOCHI_BMP_RAW_SIZE 1024  // 128*64/8
