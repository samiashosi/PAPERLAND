// ============================================================
// village_objects.h - Chapter 2 buildings and mechanisms:
// clock tower, windmill, marketplace, fountain, houses, gear art.
// ============================================================
#ifndef VILLAGE_OBJECTS_H
#define VILLAGE_OBJECTS_H

#include "shared/paper.h"

namespace village_obj
{
    enum Target
    {
        T_NONE, T_CLOCK, T_WINDMILL, T_FRUIT_STALL, T_BAKERY, T_FLOWER_SHOP, T_BASKET, T_FOUNTAIN
    };

    void init();
    void update(float dt);

    void drawHouse(int i);          // 0..2
    void drawClockTower();
    void drawWindmill();
    void drawMarket();              // all three booths, bunting, basket
    void drawFountain();

    // one gear: type 0 golden, 1 silver, 2 crystal; rot in degrees
    void drawGear(float x, float y, float r, int type, float rot, float alpha, bool shine);
    // a plain clock face, shared with the close-up
    void drawClockFace(float cx, float cy, float r, float life);

    Target hitTest(float x, float y);
    const char* label(Target t);    // "Windmill", "Marketplace", ...
    void poke(Target t, float x, float y);   // little click reaction
    int  houseHit(float x, float y);       // -1 = none
    void pokeHouse(int i);
    float houseX(int i);
    float houseTop(int i);
    void ringBell();                // swing the tower bell
    void windmillBlade(float len, float alpha);    // one sail, pointing up (also used by the puzzle)
}

#endif
