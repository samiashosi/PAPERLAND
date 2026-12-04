// ============================================================
// castle_characters.h - Flick, Pip, Tock (shared art, identical to
// Chapters 1 and 2) and the Mysterious Dragon.
// ============================================================
#ifndef CASTLE_CHARACTERS_H
#define CASTLE_CHARACTERS_H

namespace castle_chara
{
    enum Id { C_FLICK, C_PIP, C_TOCK, C_DRAGON, C_PORTRAIT, C_COUNT };   // C_PORTRAIT only speaks (a painting)
    enum Mood { M_IDLE, M_SURPRISE, M_THINK, M_HAPPY, M_POINT, M_LAUGH };

    void init();
    void update(float dt);
    void drawHeroes();
    void drawDragon();
    void drawPortrait(int who, float cx, float cy, float r);
    const char* name(int id);

    // heroes
    void walkTo(int id, float x, float speed);
    void place(int id, float x, int dir);
    bool arrived(int id);
    bool allArrived();
    void face(int id, int dir);
    void lookAt(float x, float y);
    void setMood(int id, int mood, float seconds);
    void setSpeaker(int id);
    int  speaker();
    void celebrate(float amount);
    void setGround(float y);                    // floor line of the current room
    void setLevitate(float amount);             // 0..1 heroes float upward (upside-down tower)
    void setTilt(float deg);                    // heroes tumble while floating
    void hideHeroes();
    float posX(int id);
    float posY(int id);
    int  heroHit(float x, float y);
    void heroPoke(int id);

    // dragon: appears and disappears in a swirl; flies, hovers or perches
    void dragonAppear(float x, float y, int dir, float scale, bool fly);
    void dragonDisappear();
    void dragonMove(float x, float y);
    void dragonFace(int dir);
    void dragonSpread(bool on);
    void dragonSmile(float seconds);
    void dragonLower(float seconds);            // lowers its head (confession)
    bool dragonVisible();
    bool dragonHit(float x, float y);
}

#endif
