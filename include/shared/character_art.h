// ============================================================
// character_art.h - Flick the fox and Pip the rabbit (shared art)
//   dir  : +1 faces right, -1 faces left
//   walk : walk-cycle phase (radians), 0 = standing
//   jump : height above the ground in px
//   talk : 0..1 mouth/head animation while speaking
// ============================================================
#ifndef SHARED_CHARACTER_ART_H
#define SHARED_CHARACTER_ART_H

#include "shared/paper.h"

namespace chara
{
    void drawFlick(float x, float y, float s, int dir, float walk, float jump, float talk);
    // Tock the mouse (Chapter 2 design); wave = raised arm angle in degrees, look = 0..1 perk
    void drawTock(float x, float y, float s, int dir, float walk, float jump, float talk, float wave, float look);
    void drawPip(float x, float y, float s, int dir, float hop, float jump, float talk);
}

#endif
