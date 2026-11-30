// ============================================================
// village_layout.h - Chapter 2 positions and constants
// (logical 1000 x 650 space, origin bottom-left)
// ============================================================
#ifndef VILLAGE_LAYOUT_H
#define VILLAGE_LAYOUT_H

namespace village
{
    // paper stage
    const float L = 62.0f;
    const float R = 938.0f;
    const float B = 100.0f;
    const float T = 586.0f;
    const float HORIZON = 300.0f;

    // clock tower (centre of the village)
    const float CLOCK_X = 500.0f;
    const float CLOCK_BASE = 262.0f;        // ground line at its feet
    const float CLOCK_FACE_Y = 352.0f;      // centre of the clock face
    const float CLOCK_FACE_R = 38.0f;

    // windmill on the raised hill (left)
    const float WIND_X = 185.0f;
    const float WIND_BASE = 292.0f;
    const float WIND_HUB_Y = 392.0f;

    // fountain in the square
    const float FOUNT_X = 500.0f;
    const float FOUNT_Y = 168.0f;

    // marketplace (right): three booths along one ground line
    const float MARKET_BASE = 222.0f;
    const float FRUIT_X = 735.0f, BAKERY_X = 818.0f, FLOWER_X = 900.0f;
    const float BOOTH_HALF = 38.0f;
    const float BASKET_X = 748.0f, BASKET_Y = 196.0f;   // the special basket

    // river (runs from behind the hills toward the viewer) and its bridge
    const float BRIDGE_X = 351.0f;
    const float BRIDGE_Y = 190.0f;

    // where the heroes and friends stand
    const float HERO_Y = 112.0f;
}

#endif
