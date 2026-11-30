// ============================================================
// village_effects.h - Chapter 2 effects: sparkles, collection
// bursts, restoration light and celebration confetti.
// Uses the shared particle pool; nothing here touches Chapter 1.
// ============================================================
#ifndef VILLAGE_EFFECTS_H
#define VILLAGE_EFFECTS_H

#include "shared/particles.h"

namespace village_fx
{
    void init();
    void update(float dt);
    void drawFront();                       // sparkles, confetti (on top of the village)

    fx::ParticleSystem& particles();
    void sparkleBurst(float x, float y, int n, bool gold);
    void confetti(float x, float y, int n);      // paper confetti falling from (x,y)
    void goldDust(float x, float y);

    // butterflies appear when the village is alive; clicks and flower touches excite them
    void drawButterflies(float alive);
    void exciteButterflies(float x, float y);
    bool pokeButterfly(float x, float y, bool react);             // soft golden motes around a gear
}

#endif
