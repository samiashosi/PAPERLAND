// ============================================================
// castle_objects.h - the castle itself, drawbridge, flags, windows
// and the treasure chest.
// ============================================================
#ifndef CASTLE_OBJECTS_H
#define CASTLE_OBJECTS_H

namespace castle_obj
{
    void init();
    void update(float dt);

    void drawCastle();             // walls, towers (one leans, one floats), keep, roofs, flags, windows
    void drawBridge();             // drawbridge with chains
    void drawBell();               // the castle bell by the moat
    void drawBird();               // tiny bird popping out of the tower

    bool bridgeHit(float x, float y);
    bool bellHit(float x, float y);
    bool castleHit(float x, float y);
    int  windowHit(float x, float y);       // window index or -1

    void bridgePoke();
    void ringBell();
    void moveTower();                        // the tower that moves
    void windowEyes(int i);                  // a pair of eyes looks out
    void birdPop();
    void flagFlutter(float amount);
    float bellSwing();

    // paper props used by several rooms
    void drawFragment(float x, float y, float s, float rot, float glowA);
    void drawStoryPage(float cx, float cy, float s, float fill, float glowA, bool blankEnd);
    void drawSymbol(int which, float x, float y, float r, float glowA, bool lit);   // 0 heart, 1 flower, 2 key
}

#endif
