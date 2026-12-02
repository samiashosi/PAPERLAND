// ============================================================
// castle_characters.h - Flick, Pip, Tock (shared art, identical to
// Chapters 1 and 2) and the friendly Castle Dragon.
// ============================================================
#ifndef CASTLE_CHARACTERS_H
#define CASTLE_CHARACTERS_H

namespace castle_chara
{
    enum Id { C_FLICK, C_PIP, C_TOCK, C_DRAGON, C_COUNT };
    enum Mood { M_IDLE, M_SURPRISE, M_THINK, M_HAPPY, M_POINT };

    void init();
    void update(float dt);
    void drawHeroes();
    void drawDragon();
    void drawPortrait(int who, float cx, float cy, float r);
    const char* name(int id);

    // movement
    void walkTo(int id, float x, float speed);   // heroes walk along the ground line
    void place(int id, float x, int dir);
    bool arrived(int id);
    bool allArrived();
    void face(int id, int dir);
    void lookAt(float x, float y);               // heroes turn toward a point
    void setMood(int id, int mood, float seconds);
    void setSpeaker(int id);                     // -1 = nobody
    void celebrate(float amount);                // 0..1 everyone jumps / dragon loops
    float posX(int id);
    float posY(int id);

    // dragon
    void dragonEnter();
    bool dragonVisible();
    void dragonBreatheFire();
    void dragonCelebrate(bool on);
    void dragonMouth(float& x, float& y, int& dir);
    bool dragonHit(float x, float y);
    int  heroHit(float x, float y);              // -1 = nobody
    void heroPoke(int id);
}

#endif
