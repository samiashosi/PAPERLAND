#include "chapters/chapter3/castle_layout.h"
#include "shared/paper.h"

namespace castle
{
// x, y (centre), width, height - ordered so the awakening sweeps the castle from the gate upward
static const float WIN[WINDOW_COUNT][4] = {
    { 500, 268, 0, 0 },          // placeholder, replaced below (gate lamp handled by the arch)
    { 440, 330, 14, 22 }, { 560, 330, 14, 22 },
    { 345, 338, 14, 24 }, { 655, 338, 14, 24 },
    { 500, 345, 16, 26 },
    { 345, 384, 12, 20 }, { 655, 384, 12, 20 },
    { 478, 418, 11, 18 }, { 522, 418, 11, 18 },
    { 436, 424, 10, 16 }, { 564, 424, 10, 16 },
    { 232, 318, 12, 20 }, { 768, 318, 12, 20 },
    { 290, 272, 10, 16 }, { 710, 272, 10, 16 } };

void windowPos(int i, float& x, float& y, float& w, float& h)
{
    if (i < 0) i = 0;
    if (i >= WINDOW_COUNT) i = WINDOW_COUNT - 1;
    x = WIN[i][0]; y = WIN[i][1]; w = WIN[i][2]; h = WIN[i][3];
    if (i == 0) { x = 500; y = 284; w = 12; h = 18; }        // lantern window above the arch
}

void flagPos(int i, float& x, float& y)
{
    static const float F[FLAG_COUNT][2] = { { 345, 510 }, { 655, 510 }, { 500, 553 }, { 232, 432 }, { 768, 432 } };
    if (i < 0) i = 0;
    if (i >= FLAG_COUNT) i = FLAG_COUNT - 1;
    x = F[i][0]; y = F[i][1];
}

float unfoldStage(float unfold, float start, float end) { return pl::stage(unfold, start, end); }
}
