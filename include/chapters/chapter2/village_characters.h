// ============================================================
// village_characters.h - everyone who lives in (or visits) the
// Paper Village: Flick, Pip, Tock, Professor Owl, villagers, birds.
// Flick and Pip use the shared art so they look exactly as in
// Chapter 1.
// ============================================================
#ifndef VILLAGE_CHARACTERS_H
#define VILLAGE_CHARACTERS_H

#include "shared/paper.h"

namespace village_chara
{
    enum Id
    {
        C_FLICK, C_PIP, C_TOCK, C_OWL,
        C_FRUITSELLER, C_BAKER, C_FLORIST, C_WALKER, C_CAT, C_OLDMAN, C_KID1, C_KID2,
        C_COUNT
    };
    enum Mood { M_IDLE, M_WAVE, M_SURPRISE, M_HAPPY, M_THINK, M_INTERACT };

    void init();
    void update(float dt);
    void drawBirds();
    void drawAll();                                     // every character, back to front
    void drawPortrait(int who, float cx, float cy, float r);   // C_FLICK..C_OWL

    int  hitTest(float x, float y);                     // -1 = nobody
    void setSpeaker(int id);                            // -1 = nobody talks
    void setMood(int id, int mood, float seconds);
    void bubble(int id, const char* text, float seconds);
    void clearBubbles();
    bool pokeBird(float x, float y, bool react);        // startle the bird under the mouse
    void moveHero(int dir, float dt);                   // arrow keys: Flick walks, Pip follows
    void celebrate(float amount);                       // 0..1 everybody cheers
    const char* name(int id);
    bool isNamedHero(int id);
    float posX(int id);
    float posY(int id);
    void drawOwlAt(float x, float y, float scale, int dir, float jump, bool happy, float time);   // for ending scenes
}

#endif
