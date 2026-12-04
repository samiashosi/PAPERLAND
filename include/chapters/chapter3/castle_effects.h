// ============================================================
// castle_effects.h - stars, particles, glow, fire and the portal.
// ============================================================
#ifndef CASTLE_EFFECTS_H
#define CASTLE_EFFECTS_H

#include "shared/particles.h"

namespace castle_fx
{
    void init();
    void update(float dt);

    fx::ParticleSystem& particles();
    void drawStars(float visible);                 // twinkling stars (behind the mountains)
    void drawParticles();                          // sparkles / motes / leaves
    void drawLightOverlay();                       // golden glow, awakening light

    void sparkleBurst(float x, float y, int n, bool gold);
    void goldRising(float x, float y, int n);      // gold particles float upward
    void flame(float x, float y, int dir, float power);   // dragon breath (emit + draw)
    void drawFlames();
    void shootingStar();
    void ripple(float x, float y);                 // water ring
    void drawRipples();
    void pulseMoon();
    float moonPulse();
    void confetti(float x, float y, int n);

    void swirl(float x, float y, int n, bool gold);      // magical swirl (dragon appearing / vanishing)
    void birds(float x, float y, int n);                 // startled birds fly away
    void dust(float x, float y, int n);                  // grey dust puffs (sneezing book)
    void fireJump(float x, float y);                     // small magical flame hops out
    void setAmbient(float x1, float y1, float x2, float y2, float rate, bool warm);   // floating motes region
    void drawBirds();
}

#endif
