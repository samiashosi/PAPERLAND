#include <GL/freeglut.h>
#include <cmath>

#include "chapters/chapter3/castle_characters.h"
#include "chapters/chapter3/castle_effects.h"
#include "chapters/chapter3/castle_layout.h"
#include "chapters/chapter3/castle_state.h"
#include "shared/audio.h"
#include "shared/character_art.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle;

namespace castle_chara
{
struct Hero
{
    float x, y, dir, walk, target, speed;
    bool walking;
    int mood; float moodT, moodDur;
    float talk, hop, lookTimer;
    bool lock;
};
static Hero g_h[3];
static float g_t = 0.0f, g_cheer = 0.0f, g_ground = ROOM_HERO_Y - 4, g_lev = 0.0f, g_tilt = 0.0f;
static int g_speaker = -1;

// dragon
enum { DR_HIDDEN, DR_FLY, DR_HOVER };
static int   g_dMode = DR_HIDDEN;
static float g_dScale = 1.0f, g_dShow = 0.0f, g_dShowT = 0.0f;       // g_dShow: 0..1 grow-in, spin-out
static bool  g_dLeaving = false;
static float g_dPath = 0.0f, g_dFace = -1.0f, g_dTx = 0, g_dTy = 0, g_dx = 1200.0f, g_dy = 560.0f;
static float g_flapPhase = 0.0f, g_dSpread = 0.0f, g_dSmile = 0.0f, g_dLower = 0.0f;
static bool  g_dSpreadOn = false;

const char* name(int id)
{
    static const char* n[] = { "Flick", "Pip", "Tock", "Ember the Friendly Dragon", "Portrait" };
    return (id >= 0 && id < C_COUNT) ? n[id] : "";
}

void init()
{
    g_t = 0; g_cheer = 0; g_speaker = -1; g_ground = ROOM_HERO_Y - 4; g_lev = 0; g_tilt = 0;
    static const float xs[3] = { -90, -150, -210 }, ys[3] = { 0, -8, 4 };
    for (int i = 0; i < 3; i++)
    {
        Hero& h = g_h[i];
        h.x = xs[i]; h.y = g_ground + ys[i]; h.dir = 1; h.walk = 0; h.target = h.x; h.speed = 0; h.walking = false;
        h.mood = M_IDLE; h.moodT = 0; h.moodDur = 0; h.talk = 0; h.hop = 0; h.lookTimer = 2.5f + i * 1.3f; h.lock = false;
    }
    g_dMode = DR_HIDDEN; g_dScale = 1; g_dShow = 0; g_dLeaving = false; g_dPath = 0; g_dFace = -1; g_dx = 1200; g_dy = 560;
    g_flapPhase = 0; g_dSpread = 0; g_dSmile = 0; g_dLower = 0; g_dSpreadOn = false;
}

void setGround(float y) { float d = y - g_ground; g_ground = y; for (int i = 0; i < 3; i++) g_h[i].y += d; }
void setLevitate(float a) { g_lev = clamp01(a); }
void setTilt(float d) { g_tilt = d; }
void hideHeroes() { for (int i = 0; i < 3; i++) { g_h[i].x = g_h[i].target = -200 - i * 40; g_h[i].walking = false; } }

void walkTo(int id, float x, float speed)
{
    if (id < 0 || id > 2) return;
    Hero& h = g_h[id];
    h.target = x; h.speed = speed; h.walking = true; h.lock = false;
    h.dir = (x >= h.x) ? 1.0f : -1.0f;
}
void place(int id, float x, int dir) { if (id < 0 || id > 2) return; g_h[id].x = g_h[id].target = x; g_h[id].dir = (float)dir; g_h[id].walking = false; g_h[id].walk = 0; }
bool arrived(int id) { return id < 0 || id > 2 || !g_h[id].walking; }
bool allArrived() { return arrived(0) && arrived(1) && arrived(2); }
void face(int id, int dir) { if (id >= 0 && id < 3) { g_h[id].dir = (float)dir; g_h[id].lock = true; } }
void lookAt(float x, float)
{
    for (int i = 0; i < 3; i++) if (!g_h[i].walking) { g_h[i].dir = (x >= g_h[i].x) ? 1.0f : -1.0f; g_h[i].lock = true; }
}
void setMood(int id, int mood, float seconds)
{
    if (id < 0 || id > 2) return;
    g_h[id].mood = mood; g_h[id].moodT = 0; g_h[id].moodDur = seconds;
}
void setSpeaker(int id) { g_speaker = id; }
int speaker() { return g_speaker; }
void celebrate(float a) { g_cheer = clamp01(a); }
float posX(int id) { return id == C_DRAGON ? g_dx : g_h[id].x; }
float posY(int id) { return id == C_DRAGON ? g_dy : g_h[id].y; }

// ---------------- dragon ----------------
static void pathPos(float t, float& x, float& y, float& dirOut)
{
    x = 500 + 285 * std::sin(t * 0.42f);
    y = 470 + 34 * std::sin(t * 0.9f + 1.0f);
    dirOut = std::cos(t * 0.42f) >= 0 ? 1.0f : -1.0f;
}
void dragonAppear(float x, float y, int dir, float scale, bool fly)
{
    g_dMode = fly ? DR_FLY : DR_HOVER; g_dScale = scale; g_dLeaving = false; g_dShow = 0.0f; g_dShowT = 0;
    g_dFace = dir >= 0 ? 1.0f : -1.0f; g_dTx = x; g_dTy = y;
    if (fly) { g_dPath = 0.5f; float pd; pathPos(g_dPath, g_dx, g_dy, pd); g_dFace = pd; }
    else { g_dx = x; g_dy = y; }
    castle_fx::swirl(g_dx, g_dy, 36, false);
    audio::play(audio::SFX_FLAP);
}
void dragonDisappear()
{
    if (g_dMode == DR_HIDDEN || g_dLeaving) return;
    g_dLeaving = true;
    castle_fx::swirl(g_dx, g_dy, 40, true);
    audio::play(audio::SFX_WHIRR);
}
void dragonMove(float x, float y) { g_dTx = x; g_dTy = y; if (g_dMode == DR_FLY) g_dMode = DR_HOVER; }
void dragonFace(int dir) { g_dFace = dir >= 0 ? 1.0f : -1.0f; }
void dragonSpread(bool on) { g_dSpreadOn = on; }
void dragonSmile(float s) { g_dSmile = s; }
void dragonLower(float s) { g_dLower = s; }
bool dragonVisible() { return g_dMode != DR_HIDDEN && !g_dLeaving; }
bool dragonHit(float x, float y)
{
    return dragonVisible() && g_dShow > 0.5f && inEllipse(x, y, g_dx, g_dy + 4, 80 * g_dScale, 44 * g_dScale);
}

static void decay(float& v, float dt) { if (v > 0) { v -= dt; if (v < 0) v = 0; } }

void update(float dt)
{
    g_t += dt;
    for (int i = 0; i < 3; i++)
    {
        Hero& h = g_h[i];
        if (h.walking)
        {
            float d = h.target - h.x, step = h.speed * dt;
            if (std::fabs(d) <= step) { h.x = h.target; h.walking = false; h.walk = 0; }
            else { h.x += (d > 0 ? step : -step); h.walk += dt * h.speed * 0.085f; }
        }
        if (h.moodDur > 0) { h.moodT += dt; if (h.moodT >= h.moodDur) { h.mood = M_IDLE; h.moodDur = 0; } }
        float want = (g_speaker == i) ? 1.0f : 0.0f;
        h.talk += (want - h.talk) * clamp01(dt * 10.0f);
        // idle "look around"
        if (!h.walking && !h.lock && g_speaker != i)
        {
            h.lookTimer -= dt;
            if (h.lookTimer <= 0) { h.dir = -h.dir; h.lookTimer = 2.5f + rnd(0, 3.0f); }
        }
    }
    // dragon
    if (g_dMode != DR_HIDDEN)
    {
        g_dShowT += dt;
        if (g_dLeaving)
        {
            g_dShow -= dt * 1.3f;
            if (rnd() < dt * 40) castle_fx::swirl(g_dx, g_dy, 2, true);
            if (g_dShow <= 0) { g_dShow = 0; g_dMode = DR_HIDDEN; g_dLeaving = false; }
        }
        else g_dShow = clamp01(g_dShow + dt * 1.4f);
        if (g_dMode == DR_FLY)
        {
            g_dPath += dt;
            float px, py, pd; pathPos(g_dPath, px, py, pd);
            g_dx = px; g_dy = py;
            g_dFace += (pd - g_dFace) * clamp01(dt * 4.0f);
        }
        else
        {
            g_dx += (g_dTx - g_dx) * clamp01(dt * 2.5f);
            g_dy += (g_dTy + std::sin(g_t * 2.2f) * 7.0f - g_dy) * clamp01(dt * 5.0f);       // floating idle
        }
        g_dSpread += ((g_dSpreadOn ? 1.0f : 0.0f) - g_dSpread) * clamp01(dt * 3.0f);
        g_flapPhase += dt * (g_dSpreadOn ? 4.0f : 8.0f);
        decay(g_dSmile, dt); decay(g_dLower, dt);
    }
    // heroes celebrating: shower of little stars
    if (g_cheer > 0.5f && rnd() < dt * 4) castle_fx::sparkleBurst(rnd(400, 700), rnd(140, 220), 3, rnd() < 0.5f);
}

int heroHit(float x, float y)
{
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < 3; i++)
    {
        float cx = g_h[i].x, cy = g_h[i].y + 44;
        if (inEllipse(x, y, cx, cy, 30, 56))
        {
            float d = std::fabs(x - cx) + std::fabs(y - cy);
            if (d < bd) { bd = d; best = i; }
        }
    }
    return best;
}
void heroPoke(int id)
{
    if (id < 0 || id > 2) return;
    setMood(id, M_HAPPY, 1.2f);
    castle_fx::sparkleBurst(g_h[id].x, g_h[id].y + 70, 8, true);
    audio::play(id == 1 ? audio::SFX_BOING : audio::SFX_HOP);
}

// ---------------- drawing ----------------
static void moodIcon(const Hero& h, float topY)
{
    if (h.mood == M_IDLE || h.moodDur <= 0) return;
    float u = h.moodT / h.moodDur, a = u < 0.15f ? u / 0.15f : (u > 0.8f ? (1 - u) / 0.2f : 1.0f);
    a = clamp01(a);
    float x = h.x + 16, y = topY + 6 + std::sin(g_t * 6) * 2;
    if (h.mood == M_SURPRISE) { circle(x, y + 8, 11, Col(1.0f, 0.85f, 0.3f, a)); textCentered(x, y + 3, "!", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.5f, 0.15f, 0.1f, a)); }
    else if (h.mood == M_THINK) { circle(x, y + 8, 11, Col(0.85f, 0.9f, 1.0f, a)); textCentered(x, y + 3, "?", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.2f, 0.2f, 0.5f, a)); }
    else if (h.mood == M_HAPPY) star(x, y + 8, 11, 5, 5, g_t * 60, Col(1.0f, 0.88f, 0.35f, a));
    else if (h.mood == M_LAUGH) { circle(x, y + 8, 12, Col(1.0f, 0.95f, 0.75f, a)); textCentered(x, y + 4, "ha!", GLUT_BITMAP_HELVETICA_12, Col(0.5f, 0.25f, 0.1f, a)); }
}

static void drawHero(int id)
{
    const Hero& h = g_h[id];
    const float s = 0.95f;
    float jump = 0;
    if (g_cheer > 0.01f) jump += std::fabs(std::sin(g_t * 5.5f + id * 0.9f)) * 14.0f * g_cheer;
    if (h.mood == M_HAPPY) jump += std::fabs(std::sin(h.moodT * 9.0f)) * 12.0f;
    if (h.mood == M_SURPRISE) jump += std::sin(clamp01(h.moodT / 0.4f) * PI) * 16.0f;
    if (h.mood == M_LAUGH) jump += std::fabs(std::sin(h.moodT * 14.0f)) * 7.0f;
    float lev = g_lev * (70.0f + 18.0f * std::sin(g_t * 1.7f + id * 2.0f));
    float tilt = g_lev * g_tilt * (id == 1 ? -1.0f : 1.0f) + (h.mood == M_LAUGH ? std::sin(h.moodT * 14.0f) * 4.0f : 0.0f);
    ellipse(h.x, h.y - 2, 24 * s * (1.0f - 0.4f * g_lev), 5, Col(0, 0, 0, 0.22f * (1.0f - clamp01((jump + lev) / 40.0f))));
    glPushMatrix();
    glTranslatef(h.x, h.y + lev + 40, 0); glRotatef(tilt, 0, 0, 1); glTranslatef(-h.x, -(h.y + lev + 40), 0);
    jump += lev;
    int dir = h.dir >= 0 ? 1 : -1;
    if (id == C_FLICK) chara::drawFlick(h.x, h.y, s, dir, h.walk, jump, h.talk);
    else if (id == C_PIP) chara::drawPip(h.x, h.y, s, dir, h.walk != 0 ? std::fabs(std::sin(h.walk)) : 0.0f, jump, h.talk);
    else
    {
        float wave = 0, look = 0;
        if (h.mood == M_POINT) { wave = 115.0f + std::sin(g_t * 10) * 10; look = 1; }
        if (g_cheer > 0.01f) { wave = 110.0f + std::sin(g_t * 11) * 14; look = 1; }
        if (h.mood == M_SURPRISE || h.mood == M_THINK) look = 1;
        chara::drawTock(h.x, h.y, s, dir, h.walk, jump, h.talk, wave, look);
    }
    glPopMatrix();
    moodIcon(h, h.y + 62 * s + jump);
}

void drawHeroes()
{
    int order[3] = { 0, 1, 2 };
    for (int i = 0; i < 3; i++)
        for (int j = i + 1; j < 3; j++)
            if (g_h[order[j]].y > g_h[order[i]].y) { int t = order[i]; order[i] = order[j]; order[j] = t; }
    for (int k = 0; k < 3; k++) if (g_h[order[k]].x > -40) drawHero(order[k]);
}

static void wing(float flap, bool back)
{
    Col m = back ? Col(0.72f, 0.45f, 0.85f) : Col(0.95f, 0.55f, 0.80f);
    Col bone = back ? Col(0.40f, 0.28f, 0.60f) : Col(0.50f, 0.32f, 0.66f);
    glPushMatrix();
    glTranslatef(-6, 18, 0);
    glRotatef(flap + (back ? 8.0f : 0.0f), 0, 0, 1);
    float p[] = { 0, 0, -36, 40, -26, 74, -4, 60, 14, 84, 30, 50, 44, 20 };
    poly(p, 7, m);
    line(0, 0, -26, 74, 3, bone); line(0, 0, 14, 84, 3, bone); line(0, 0, 44, 20, 3, bone);
    glPopMatrix();
}

void drawDragon()
{
    if (g_dMode == DR_HIDDEN || g_dShow <= 0.01f) return;
    float grow = easeOutBack(clamp01(g_dShow));
    float s = g_dScale * grow;
    float spin = g_dLeaving ? (1.0f - g_dShow) * 360.0f : 0.0f;
    float tilt = std::sin(g_flapPhase * 0.5f) * 3.0f + spin;
    float flap = std::sin(g_flapPhase) * (g_dSpread > 0.5f ? 14.0f : 30.0f) + g_dSpread * 38.0f;
    float eyeGlow = 0.35f + 0.25f * std::sin(g_t * 3.0f);
    glow(g_dx, g_dy, 130 * s, Col(0.8f, 0.6f, 1.0f, 0.12f + 0.10f * st().light));
    glPushMatrix();
    glTranslatef(g_dx, g_dy, 0);
    glScalef(g_dFace >= 0 ? std::fmax(g_dFace, 0.08f) : std::fmin(g_dFace, -0.08f), 1.0f, 1.0f);   // squash while turning
    glRotatef(tilt, 0, 0, 1);
    glScalef(s, s, 1);
    Col body(0.30f, 0.72f, 0.62f), dark(0.20f, 0.52f, 0.52f), belly(1.0f, 0.88f, 0.55f);
    // tail
    float tp[10];
    for (int i = 0; i < 5; i++)
    {
        float t = i / 4.0f;
        tp[i * 2] = -38 - t * 78; tp[i * 2 + 1] = -4 - t * 8 + std::sin(g_t * 3.2f - t * 3.5f) * 14 * t;
    }
    ribbonTaper(tp, 5, 22, 4, body);
    tri(tp[8] - 16, tp[9] + 3, tp[8] + 2, tp[9] + 14, tp[8] + 2, tp[9] - 14, Col(1.0f, 0.62f, 0.45f));
    wing(flap, true);
    // back legs
    ellipse(-18, -26, 9, 12, dark); ellipse(18, -26, 9, 12, dark);
    // body, belly, spikes
    paperShadow(3, -3, 0.18f);
    ellipse(0, 0, 52, 31, body);
    noShadow();
    ellipse(2, -9, 42, 18, belly);
    for (int i = 0; i < 6; i++)
        for (int b = 0; b < 1; b++)
            tri(-36 + i * 13, 22 - i * 0.5f, -30 + i * 13, 22 + 12, -24 + i * 13, 22 - i * 0.5f, Col(0.95f, 0.45f, 0.70f));
    for (int i = 0; i < 4; i++) line(-30 + i * 18, -4, -22 + i * 18, -4, 1.2f, withA(Col(0.9f, 0.7f, 0.3f), 0.7f));
    // neck + head (lowers during the confession)
    glPushMatrix(); glTranslatef(30, 10, 0); glRotatef(g_dLower > 0 ? -16.0f : 0.0f, 0, 0, 1); glTranslatef(-30, -10, 0);
    const float neck[6] = { 28, 8, 40, 20, 52, 24 };
    ribbonTaper(neck, 3, 20, 18, body);
    circle(56, 22, 22, body);
    ellipse(76, 15, 17, 12, shade(body, 1.08f));                       // snout
    circle(84, 19, 2.4f, Col(0.15f, 0.25f, 0.28f)); circle(77, 20, 2.0f, Col(0.15f, 0.25f, 0.28f));   // nostrils
    // horns
    tri(44, 38, 54, 40, 46, 62, Col(1.0f, 0.82f, 0.30f)); tri(58, 40, 68, 38, 64, 60, Col(0.95f, 0.72f, 0.25f));
    // eye
    glow(61, 28, 20, Col(1.0f, 0.9f, 0.45f, eyeGlow));
    circle(60, 28, 7.0f, Col(1, 1, 1)); circle(62, 28, 4.0f, Col(0.18f, 0.12f, 0.30f)); circle(63.5f, 30, 1.4f, Col(1, 1, 1));
    // friendly smile + blush
    float sm[10];
    for (int i = 0; i < 5; i++) { float t = i / 4.0f; sm[i * 2] = 70 + t * 18; sm[i * 2 + 1] = 11 - std::sin(t * PI) * (g_dSmile > 0 ? 8.0f : (g_dLower > 0 ? -2.5f : 5.0f)); }
    ribbon(sm, 5, 2.0f, Col(0.2f, 0.25f, 0.30f));
    circle(66, 14, 5, Col(1.0f, 0.62f, 0.70f, 0.55f));
    glPopMatrix();
    // front legs + feet
    ellipse(-6, -30, 9, 13, body); ellipse(30, -28, 9, 13, body);
    circle(-4, -42, 6, Col(1.0f, 0.82f, 0.45f)); circle(32, -40, 6, Col(1.0f, 0.82f, 0.45f));
    wing(flap * 0.9f + 6, false);
    glPopMatrix();
}

// ---------------- portraits ----------------
void drawPortrait(int who, float cx, float cy, float r)
{
    float k = r / 34.0f;
    glPushMatrix();
    glTranslatef(cx, cy, 0);
    glScalef(k, k, 1);
    circle(0, 0, 36, Col(0.99f, 0.94f, 0.82f));
    ring(0, 0, 36, 39, Col(0.62f, 0.42f, 0.22f));
    if (who == C_FLICK)
    {
        tri(-24, 12, -8, 20, -22, 36, Col(0.95f, 0.52f, 0.18f)); tri(24, 12, 8, 20, 22, 36, Col(0.95f, 0.52f, 0.18f));
        tri(-20, 17, -11, 21, -20, 30, Col(0.22f, 0.12f, 0.08f)); tri(20, 17, 11, 21, 20, 30, Col(0.22f, 0.12f, 0.08f));
        ellipse(0, -2, 26, 22, Col(0.95f, 0.52f, 0.18f));
        tri(-26, -8, 0, -26, 26, -8, Col(1.0f, 0.96f, 0.86f));
        circle(0, -12, 4, Col(0.22f, 0.12f, 0.08f));
        circle(-10, 4, 3.3f, Col(0.22f, 0.12f, 0.08f)); circle(10, 4, 3.3f, Col(0.22f, 0.12f, 0.08f));
        circle(-9, 5, 1.1f, Col(1, 1, 1)); circle(11, 5, 1.1f, Col(1, 1, 1));
    }
    else if (who == C_PIP)
    {
        ellipse(-9, 24, 6.5f, 20, Col(1.0f, 0.97f, 0.95f)); ellipse(9, 24, 6.5f, 20, Col(1.0f, 0.97f, 0.95f));
        ellipse(-9, 24, 3.5f, 15, Col(1.0f, 0.72f, 0.78f)); ellipse(9, 24, 3.5f, 15, Col(1.0f, 0.72f, 0.78f));
        circle(0, -2, 24, Col(1.0f, 0.97f, 0.95f));
        circle(-9, 3, 3.3f, Col(0.22f, 0.12f, 0.08f)); circle(9, 3, 3.3f, Col(0.22f, 0.12f, 0.08f));
        circle(-8, 4, 1.1f, Col(1, 1, 1)); circle(10, 4, 1.1f, Col(1, 1, 1));
        circle(0, -6, 3, Col(1.0f, 0.6f, 0.7f));
        circle(-15, -6, 4, Col(1.0f, 0.7f, 0.75f, 0.6f)); circle(15, -6, 4, Col(1.0f, 0.7f, 0.75f, 0.6f));
    }
    else if (who == C_TOCK)
    {
        circle(-19, 17, 12, Col(0.74f, 0.72f, 0.78f)); circle(19, 17, 12, Col(0.74f, 0.72f, 0.78f));
        circle(-19, 17, 7.5f, Col(1.0f, 0.74f, 0.80f)); circle(19, 17, 7.5f, Col(1.0f, 0.74f, 0.80f));
        circle(0, -1, 25, Col(0.74f, 0.72f, 0.78f));
        ellipse(0, -9, 13, 9, Col(0.92f, 0.88f, 0.90f));
        circle(0, -5, 3, Col(1.0f, 0.65f, 0.75f));
        circle(-9, 5, 3.3f, Col(0.15f, 0.08f, 0.05f)); circle(9, 5, 3.3f, Col(0.15f, 0.08f, 0.05f));
        ring(-9, 18, 5, 7.5f, Col(0.88f, 0.66f, 0.24f)); ring(9, 18, 5, 7.5f, Col(0.88f, 0.66f, 0.24f));
    }
    else if (who == C_PORTRAIT)
    {
        circle(0, 0, 36, Col(0.35f, 0.24f, 0.45f));
        ellipse(0, -2, 22, 26, Col(0.96f, 0.82f, 0.68f));                    // face
        ellipse(0, 22, 26, 10, Col(0.85f, 0.85f, 0.90f));                    // powdered wig
        circle(-12, 14, 8, Col(0.85f, 0.85f, 0.90f)); circle(12, 14, 8, Col(0.85f, 0.85f, 0.90f));
        circle(-8, 4, 3, Col(0.2f, 0.12f, 0.1f)); circle(8, 4, 3, Col(0.2f, 0.12f, 0.1f));
        line(-14, 11, -4, 9, 2, Col(0.35f, 0.28f, 0.3f)); line(14, 11, 4, 9, 2, Col(0.35f, 0.28f, 0.3f));
        float mu[8] = { -12, -12, -4, -16, 4, -16, 12, -12 };
        ribbon(mu, 4, 3, Col(0.40f, 0.22f, 0.2f));
        ring(0, 0, 36, 40, Col(0.88f, 0.70f, 0.28f));
    }
    else
    {
        circle(0, 0, 36, Col(0.30f, 0.72f, 0.62f));
        tri(-18, 28, -6, 30, -16, 50, Col(1.0f, 0.82f, 0.30f)); tri(6, 30, 18, 28, 16, 50, Col(1.0f, 0.82f, 0.30f));
        ellipse(0, -14, 20, 14, Col(0.40f, 0.82f, 0.70f));
        circle(-4, -12, 2.2f, Col(0.15f, 0.25f, 0.28f)); circle(4, -12, 2.2f, Col(0.15f, 0.25f, 0.28f));
        circle(-12, 8, 7, Col(1, 1, 1)); circle(12, 8, 7, Col(1, 1, 1));
        circle(-11, 8, 4, Col(0.18f, 0.12f, 0.30f)); circle(13, 8, 4, Col(0.18f, 0.12f, 0.30f));
        float sm[10];
        for (int i = 0; i < 5; i++) { float t = i / 4.0f; sm[i * 2] = -12 + t * 24; sm[i * 2 + 1] = -22 - std::sin(t * PI) * 5; }
        ribbon(sm, 5, 2.0f, Col(0.2f, 0.25f, 0.30f));
        circle(-24, -6, 4, Col(1.0f, 0.62f, 0.70f, 0.55f)); circle(24, -6, 4, Col(1.0f, 0.62f, 0.70f, 0.55f));
    }
    glPopMatrix();
}
}
