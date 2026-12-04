// ============================================================
// village_characters.cpp - villagers, Tock, Professor Owl, birds
// ============================================================
#include <GL/freeglut.h>
#include <cmath>
#include <string>
#include <vector>

#include "chapters/chapter2/village_characters.h"
#include "chapters/chapter2/village_layout.h"
#include "chapters/chapter2/village_state.h"
#include "shared/character_art.h"
#include "shared/audio.h"
#include "chapters/chapter2/village_effects.h"

using namespace pl;
using namespace village;

namespace village_chara
{
struct Char
{
    float x, y, homeX, dir, walk, scale;
    int   mood; float moodT, moodDur;
    float talk;
    std::string say; float sayT;
    float phase;
};
static Char g_c[C_COUNT];
static int  g_speaker = -1;
static float g_cheer = 0.0f;
static float g_birdHop[6] = { 0, 0, 0, 0, 0, 0 };
static float g_t = 0.0f;
static float g_heroWalk = 0.0f;

static float life() { return st().worldLife; }

void init()
{
    g_t = 0.0f; g_speaker = -1; g_cheer = 0.0f; g_heroWalk = 0.0f;
    struct P { float x, y, dir, s; };
    static const P p[C_COUNT] = {
        { 560, HERO_Y + 4, 1, 1.0f },      // Flick
        { 640, HERO_Y + 2, -1, 1.0f },     // Pip
        { 452, HERO_Y + 4, 1, 1.0f },      // Tock
        { 540, CLOCK_BASE + 2, -1, 0.95f },// Professor Owl (by the tower door)
        { 700, 200, 1, 0.95f },            // fruit seller (animal)
        { 818, 196, -1, 1.0f },            // baker (animal)
        { 896, 196, -1, 0.95f },           // florist (human)
        { 580, 200, 1, 0.9f },             // villager with a basket (walks the street)
        { 420, 192, -1, 0.85f },           // animal villager (walks the street)
        { 622, 156, -1, 0.95f },           // villager by the fountain
        { 712, 136, 1, 0.62f },            // child
        { 744, 140, -1, 0.6f } };          // child
    for (int i = 0; i < C_COUNT; i++)
    {
        Char& c = g_c[i];
        c.x = c.homeX = p[i].x; c.y = p[i].y; c.dir = p[i].dir; c.scale = p[i].s;
        c.walk = 0; c.mood = M_IDLE; c.moodT = c.moodDur = 0; c.talk = 0;
        c.say = ""; c.sayT = 0; c.phase = i * 1.7f;
    }
}

const char* name(int id)
{
    static const char* n[C_COUNT] = { "Flick the Fox", "Pip the Rabbit", "Tock the Mouse", "Professor Owl",
        "Fruit seller", "Baker", "Flower shopkeeper", "Villager", "Villager", "Villager", "Child", "Child" };
    return (id >= 0 && id < C_COUNT) ? n[id] : "";
}
bool isNamedHero(int id) { return id >= C_FLICK && id <= C_OWL; }
float posX(int id) { return g_c[id].x; }
float posY(int id) { return g_c[id].y; }

void setSpeaker(int id) { g_speaker = id; }
void setMood(int id, int mood, float seconds)
{
    if (id < 0 || id >= C_COUNT) return;
    g_c[id].mood = mood; g_c[id].moodT = 0; g_c[id].moodDur = seconds;
}
void bubble(int id, const char* text, float seconds)
{
    if (id < 0 || id >= C_COUNT) return;
    g_c[id].say = text; g_c[id].sayT = seconds;
}
void clearBubbles() { for (int i = 0; i < C_COUNT; i++) { g_c[i].say = ""; g_c[i].sayT = 0; } }
void celebrate(float a) { g_cheer = a; }

void moveHero(int dir, float dt)
{
    Char& f = g_c[C_FLICK];
    f.dir = dir;
    f.x += dir * 120.0f * dt;
    if (f.x < 410) f.x = 410;
    if (f.x > 880) f.x = 880;
    g_heroWalk += dt * 9.0f;
    f.walk = g_heroWalk;
    f.moodT = f.moodDur;                       // stop other animation
}

// ------------------------------------------------------------
// update
// ------------------------------------------------------------
void update(float dt)
{
    g_t += dt;
    for (int i = 0; i < 6; i++) if (g_birdHop[i] > 0) g_birdHop[i] -= dt;
    float L_ = life();
    for (int i = 0; i < C_COUNT; i++)
    {
        Char& c = g_c[i];
        if (c.moodDur > 0.0f) { c.moodT += dt; if (c.moodT >= c.moodDur) { c.mood = M_IDLE; c.moodDur = 0; } }
        if (c.sayT > 0.0f) { c.sayT -= dt; if (c.sayT <= 0.0f) c.say = ""; }
        float target = (g_speaker == i) ? 0.5f + 0.5f * std::sin(g_t * 14.0f + i) : 0.0f;
        c.talk += (target - c.talk) * clamp01(dt * 18.0f);
    }
    // Flick's walk phase decays to a stand when the arrow key is released
    Char& f = g_c[C_FLICK];
    if (f.walk != 0.0f) { static float idleT = 0; idleT += dt; if (idleT > 0.12f) { f.walk = 0; idleT = 0; } }
    // Pip trails behind Flick
    Char& p = g_c[C_PIP];
    float want = f.x + (f.dir > 0 ? -70.0f : 70.0f);
    if (f.x != f.homeX || f.walk != 0.0f)
    {
        float d = want - p.x;
        if (std::fabs(d) > 4.0f) { p.x += (d > 0 ? 1.0f : -1.0f) * clampf(std::fabs(d) * 3.0f, 0, 120) * dt; p.walk += dt * 9.0f; p.dir = d > 0 ? 1 : -1; }
        else p.walk = 0;
    }
    else p.walk = 0;

    // street walkers move only while the village lives
    struct W { int id; float x0, x1, sp; };
    static const W w[2] = { { C_WALKER, 566, 690, 22.0f }, { C_CAT, 386, 468, 16.0f } };
    for (int k = 0; k < 2; k++)
    {
        Char& c = g_c[w[k].id];
        if (L_ > 0.3f)
        {
            c.x += c.dir * w[k].sp * L_ * dt;
            c.walk += dt * 6.0f * L_;
            if (c.x > w[k].x1) { c.x = w[k].x1; c.dir = -1; }
            if (c.x < w[k].x0) { c.x = w[k].x0; c.dir = 1; }
        }
        else c.walk = 0;
    }
}

// ------------------------------------------------------------
// small drawing helpers
// ------------------------------------------------------------
static void eyes(float x, float y, float gap, float r, float seed, bool blinkOn = true)
{
    float t = g_t + seed;
    bool blink = blinkOn && std::fmod(t, 3.6f) > 3.45f;
    if (blink)
    {
        line(x - gap - r, y, x - gap + r, y, 1.3f, Col(0.15f, 0.08f, 0.05f));
        line(x + gap - r, y, x + gap + r, y, 1.3f, Col(0.15f, 0.08f, 0.05f));
    }
    else
    {
        circle(x - gap, y, r, Col(0.15f, 0.08f, 0.05f));
        circle(x + gap, y, r, Col(0.15f, 0.08f, 0.05f));
        circle(x - gap + r * 0.3f, y + r * 0.35f, r * 0.35f, Col(1, 1, 1));
        circle(x + gap + r * 0.3f, y + r * 0.35f, r * 0.35f, Col(1, 1, 1));
    }
}

static void mouth(float x, float y, float talk)
{
    if (talk > 0.15f) ellipse(x, y, 2.4f, 1.0f + 2.0f * talk, Col(0.55f, 0.15f, 0.15f));
    else line(x - 2.2f, y, x + 2.2f, y - 0.6f, 1.1f, Col(0.40f, 0.18f, 0.14f));
}

// mood icons above the head
static void moodIcon(const Char& c, float topY)
{
    if (c.mood == M_IDLE || c.moodDur <= 0) return;
    float u = c.moodT / c.moodDur;
    float a = u < 0.8f ? 1.0f : (1.0f - u) / 0.2f;
    float x = c.x + 14 * c.scale, y = topY + 8 + std::sin(g_t * 6) * 1.5f;
    if (c.mood == M_SURPRISE)
    {
        roundRect(x - 4, y, x + 4, y + 14, 2, Col(1.0f, 0.55f, 0.20f, a));
        circle(x, y - 4, 2.4f, Col(1.0f, 0.55f, 0.20f, a));
    }
    else if (c.mood == M_THINK)
    {
        circle(x - 6, y - 2, 2.0f, Col(1, 1, 1, a)); circle(x, y + 4, 3.0f, Col(1, 1, 1, a));
        ellipse(x + 8, y + 14, 12, 8, Col(1, 1, 1, a));
        textCentered(x + 8, y + 10, "?", GLUT_BITMAP_HELVETICA_12, Col(0.4f, 0.3f, 0.5f, a));
    }
    else if (c.mood == M_HAPPY || c.mood == M_WAVE)
    {
        sparkle4(x, y + 6, 6 + 2 * std::sin(g_t * 8), g_t * 2, Col(1.0f, 0.85f, 0.3f, a));
        sparkle4(x - 12, y + 14, 4, -g_t * 2, Col(1.0f, 0.6f, 0.7f, a));
    }
}

// ------------------------------------------------------------
// Tock the Mouse (young inventor)
// ------------------------------------------------------------
static void drawTock(const Char& c, float jump)
{
    float s = c.scale, t = g_t + c.phase;
    float breath = std::sin(t * 2.0f) * 0.6f;
    float wave = (c.mood == M_WAVE) ? std::sin(g_t * 12.0f) * 14.0f : 0.0f;
    glPushMatrix();
    glTranslatef(c.x, c.y + jump, 0);
    glScalef(c.dir * s, s, 1);
    Col fur(0.74f, 0.72f, 0.78f), furD(0.60f, 0.58f, 0.66f), pink(1.0f, 0.74f, 0.80f), vest(0.28f, 0.52f, 0.72f), brass(0.88f, 0.66f, 0.24f);
    ellipse(2, 0, 20, 4.5f, Col(0, 0, 0, 0.2f));
    // tail
    float tl[] = { -10, 14, -22, 10 + std::sin(t * 2.5f) * 3, -30, 20 + std::sin(t * 2.0f) * 4, -26, 30 };
    ribbonTaper(tl, 4, 3.0f, 1.0f, pink);
    // legs
    rect(-7, 0, -2, 11, furD); rect(2, 0, 7, 11, furD);
    ellipse(-5, 1, 6, 3, Col(0.40f, 0.28f, 0.20f)); ellipse(5, 1, 6, 3, Col(0.40f, 0.28f, 0.20f));
    // body (overalls)
    paperShadow(1.5f, -1.5f, 0.2f);
    roundRect(-11, 9, 11, 33 + breath, 6, fur);
    noShadow();
    roundRect(-11, 9, 11, 24, 5, vest);
    rect(-8, 22, -5, 33, vest); rect(5, 22, 8, 33, vest);
    circle(-6.5f, 24, 1.6f, brass); circle(6.5f, 24, 1.6f, brass);
    rect(-11, 14, 11, 17, Col(0.45f, 0.30f, 0.18f));                 // tool belt
    rect(6, 10, 10, 17, brass);                                       // wrench in the belt
    // arms
    ellipse(-12, 24, 3.5f, 7, fur);
    glPushMatrix(); glTranslatef(12, 28, 0); glRotatef(-wave - (c.mood == M_INTERACT ? 50.0f : 0.0f), 0, 0, 1);
    ellipse(2, -2, 3.5f, 7, fur); glPopMatrix();
    // head
    float hy = 42 + breath;
    circle(-9, hy + 9, 8.5f, fur); circle(9, hy + 9, 8.5f, fur);      // big round ears
    circle(-9, hy + 9, 5.2f, pink); circle(9, hy + 9, 5.2f, pink);
    circle(0, hy, 11.5f, fur);
    ellipse(2, hy - 4, 6.5f, 4.5f, Col(0.92f, 0.88f, 0.90f));         // muzzle
    circle(6.8f, hy - 2, 1.8f, pink);                                 // nose
    eyes(0, hy + 2, 4.0f, 1.5f, c.phase);
    mouth(1.5f, hy - 6.5f, c.talk);
    rect(0.2f, hy - 9.5f, 2.2f, hy - 7.5f, Col(1, 1, 1));              // buck tooth
    // goggles pushed up on the forehead
    ring(-4.5f, hy + 9.5f, 3.0f, 4.6f, brass); ring(4.5f, hy + 9.5f, 3.0f, 4.6f, brass);
    circle(-4.5f, hy + 9.5f, 3.0f, Col(0.70f, 0.88f, 0.96f, 0.8f)); circle(4.5f, hy + 9.5f, 3.0f, Col(0.70f, 0.88f, 0.96f, 0.8f));
    line(-11, hy + 9, 11, hy + 9, 1.4f, Col(0.40f, 0.28f, 0.18f));
    // whiskers
    line(5, hy - 4, 14, hy - 3, 0.8f, Col(0.4f, 0.36f, 0.4f)); line(5, hy - 5, 14, hy - 7, 0.8f, Col(0.4f, 0.36f, 0.4f));
    glPopMatrix();
}

// ------------------------------------------------------------
// Professor Owl (ancient clockmaker)
// ------------------------------------------------------------
static void drawOwl(const Char& c, float jump)
{
    float s = c.scale, t = g_t + c.phase;
    float breath = std::sin(t * 1.6f) * 0.7f;
    float tilt = std::sin(t * 0.7f) * 4.0f + (c.mood == M_THINK ? 10.0f : 0.0f);
    float flap = (c.mood == M_HAPPY || c.mood == M_SURPRISE) ? std::sin(g_t * 14.0f) * 18.0f : 0.0f;
    glPushMatrix();
    glTranslatef(c.x, c.y + jump, 0);
    glScalef(c.dir * s, s, 1);
    Col br(0.55f, 0.38f, 0.24f), brD(0.42f, 0.28f, 0.18f), cream(0.96f, 0.88f, 0.70f), gold(0.90f, 0.70f, 0.24f);
    ellipse(0, 0, 18, 4, Col(0, 0, 0, 0.2f));
    // stump to perch on
    paperShadow(1.5f, -1.5f, 0.2f);
    rect(-12, 0, 12, 9, Col(0.55f, 0.40f, 0.26f));
    ellipse(0, 9, 12, 3.4f, Col(0.78f, 0.62f, 0.42f));
    noShadow();
    // feet
    for (int k = -1; k <= 1; k += 2) { line(k * 5, 10, k * 5 + 3, 13, 1.8f, Col(0.95f, 0.65f, 0.2f)); line(k * 5, 10, k * 5 - 2, 13, 1.8f, Col(0.95f, 0.65f, 0.2f)); }
    // body
    paperShadow(1.5f, -1.5f, 0.2f);
    ellipse(0, 28 + breath, 17, 21, br);
    noShadow();
    ellipse(0, 25 + breath, 11, 15, cream);
    for (int i = 0; i < 3; i++) for (int j = -1; j <= 1; j++)
        line(j * 5 - 2, 17 + i * 7 + breath, j * 5, 20 + i * 7 + breath, 1.0f, Col(0.75f, 0.60f, 0.40f));
    // bow tie
    tri(-8, 38 + breath, 0, 35 + breath, -8, 32 + breath, Col(0.82f, 0.25f, 0.28f));
    tri(8, 38 + breath, 0, 35 + breath, 8, 32 + breath, Col(0.82f, 0.25f, 0.28f));
    circle(0, 35 + breath, 2, Col(0.62f, 0.15f, 0.18f));
    // wings
    glPushMatrix(); glTranslatef(-15, 30 + breath, 0); glRotatef(flap, 0, 0, 1);
    leafShape(0, 0, 24, 11, -100, brD); glPopMatrix();
    glPushMatrix(); glTranslatef(15, 30 + breath, 0); glRotatef(-flap, 0, 0, 1);
    leafShape(0, 0, 24, 11, -80, brD); glPopMatrix();
    // head with ear tufts
    glPushMatrix(); glTranslatef(0, 52 + breath, 0); glRotatef(tilt, 0, 0, 1);
    tri(-13, 8, -6, 10, -14, 20, brD); tri(13, 8, 6, 10, 14, 20, brD);
    circle(0, 0, 14, br);
    ellipse(0, -2, 11, 10, cream);
    circle(-6, 1, 6.2f, Col(1.0f, 0.98f, 0.90f)); circle(6, 1, 6.2f, Col(1.0f, 0.98f, 0.90f));
    bool blink = std::fmod(t, 4.2f) > 4.05f;
    if (blink) { line(-9, 1, -3, 1, 1.4f, Col(0.2f, 0.12f, 0.08f)); line(3, 1, 9, 1, 1.4f, Col(0.2f, 0.12f, 0.08f)); }
    else { circle(-6, 1, 3.2f, Col(0.95f, 0.75f, 0.2f)); circle(6, 1, 3.2f, Col(0.95f, 0.75f, 0.2f));
           circle(-6, 1, 1.6f, Col(0.12f, 0.08f, 0.05f)); circle(6, 1, 1.6f, Col(0.12f, 0.08f, 0.05f)); }
    ring(-6, 1, 6.2f, 7.4f, gold); ring(6, 1, 6.2f, 7.4f, gold); line(-0.2f, 1.5f, 0.2f, 1.5f, 2.0f, gold);
    float mouthOpen = c.talk;
    tri(-2.4f, -3, 2.4f, -3, 0, -8.5f - mouthOpen * 2, Col(0.96f, 0.62f, 0.18f));
    glPopMatrix();
    glPopMatrix();
}

// ------------------------------------------------------------
// Generic villagers (human and animal)
// ------------------------------------------------------------
enum Kind { K_HUMAN, K_SQUIRREL, K_BEAR, K_CAT };
struct Look { int kind; Col skin, outfit, hair, accent; int prop; };   // prop: 0 none,1 basket,2 can,3 chef hat,4 ball,5 cane
static const Look LOOK[C_COUNT] = {
    {}, {}, {}, {},
    { K_SQUIRREL, Col(0.78f, 0.50f, 0.28f), Col(0.36f, 0.64f, 0.40f), Col(0.60f, 0.36f, 0.18f), Col(0.95f, 0.85f, 0.70f), 0 },   // fruit seller
    { K_BEAR,     Col(0.62f, 0.42f, 0.26f), Col(0.97f, 0.97f, 0.95f), Col(0.50f, 0.32f, 0.20f), Col(0.96f, 0.80f, 0.60f), 3 },   // baker
    { K_HUMAN,    Col(0.99f, 0.80f, 0.66f), Col(0.84f, 0.50f, 0.72f), Col(0.50f, 0.26f, 0.16f), Col(0.98f, 0.92f, 0.80f), 2 },   // florist
    { K_HUMAN,    Col(0.92f, 0.70f, 0.55f), Col(0.38f, 0.58f, 0.82f), Col(0.28f, 0.20f, 0.16f), Col(0.98f, 0.92f, 0.80f), 1 },   // basket walker
    { K_CAT,      Col(0.88f, 0.84f, 0.80f), Col(0.78f, 0.38f, 0.32f), Col(0.70f, 0.66f, 0.62f), Col(1.0f, 0.78f, 0.80f), 0 },    // cat
    { K_HUMAN,    Col(0.96f, 0.76f, 0.62f), Col(0.60f, 0.52f, 0.36f), Col(0.90f, 0.90f, 0.92f), Col(0.98f, 0.92f, 0.80f), 5 },   // old man
    { K_HUMAN,    Col(0.99f, 0.82f, 0.68f), Col(0.95f, 0.55f, 0.35f), Col(0.38f, 0.22f, 0.12f), Col(0.98f, 0.92f, 0.80f), 4 },   // kid
    { K_HUMAN,    Col(0.86f, 0.64f, 0.48f), Col(0.50f, 0.74f, 0.46f), Col(0.16f, 0.12f, 0.10f), Col(0.98f, 0.92f, 0.80f), 4 }     // kid
};

static void drawVillager(int id, float jump)
{
    const Char& c = g_c[id];
    const Look& lk = LOOK[id];
    float s = c.scale, t = g_t + c.phase;
    float breath = std::sin(t * 2.0f) * 0.6f;
    float swing = std::sin(c.walk) * 14.0f;
    bool worried = life() < 0.3f && st().phase != C2_ARRIVAL ? false : life() < 0.3f;
    float wave = (c.mood == M_WAVE) ? std::sin(g_t * 12.0f) * 16.0f : 0.0f;
    glPushMatrix();
    glTranslatef(c.x, c.y + jump + (c.walk != 0 ? std::fabs(std::sin(c.walk)) * 1.6f : 0), 0);
    glScalef(c.dir * s, s, 1);
    ellipse(0, 0, 15, 3.5f, Col(0, 0, 0, 0.2f));
    // tails behind the body
    if (lk.kind == K_SQUIRREL)
    {
        float tl[] = { -6, 14, -18, 20, -22, 34 + std::sin(t * 2.0f) * 2, -12, 44 };
        ribbonTaper(tl, 4, 9.0f, 3.0f, lk.hair);
    }
    if (lk.kind == K_CAT)
    {
        float tl[] = { -6, 12, -18, 14, -22 + std::sin(t * 2.6f) * 2, 26, -16, 34 };
        ribbonTaper(tl, 4, 3.4f, 1.6f, lk.hair);
    }
    // legs
    glPushMatrix(); glTranslatef(-3, 12, 0); glRotatef(swing, 0, 0, 1); rect(-2, -12, 2, 0, shade(lk.outfit, 0.7f)); ellipse(1, -12, 4, 2, Col(0.35f, 0.24f, 0.18f)); glPopMatrix();
    glPushMatrix(); glTranslatef(3, 12, 0); glRotatef(-swing, 0, 0, 1); rect(-2, -12, 2, 0, shade(lk.outfit, 0.7f)); ellipse(1, -12, 4, 2, Col(0.35f, 0.24f, 0.18f)); glPopMatrix();
    // body
    paperShadow(1.5f, -1.5f, 0.2f);
    roundRect(-9, 10, 9, 32 + breath, 6, lk.outfit);
    noShadow();
    if (lk.kind != K_HUMAN || id == C_FLORIST) rect(-6, 10, 6, 24, lk.accent);          // apron
    // arms
    float armUp = worried ? 22.0f : 0.0f;
    glPushMatrix(); glTranslatef(-9, 28, 0); glRotatef(18 + armUp + swing * 0.5f, 0, 0, 1); ellipse(0, -5, 3, 7, lk.skin); glPopMatrix();
    glPushMatrix(); glTranslatef(9, 28, 0);
    glRotatef(-18 - armUp - swing * 0.5f - (c.mood == M_WAVE ? 120.0f + wave : 0.0f) - (c.mood == M_HAPPY ? 100.0f : 0.0f), 0, 0, 1);
    ellipse(0, -5, 3, 7, lk.skin);
    if (lk.prop == 1) { roundRect(-6, -18, 8, -8, 2, Col(0.80f, 0.58f, 0.30f)); float h[] = { -5, -9, 1, -3, 7, -9 }; ribbon(h, 3, 1.4f, Col(0.6f, 0.4f, 0.2f)); circle(-1, -9, 2.4f, Col(0.9f, 0.3f, 0.3f)); }
    if (lk.prop == 2) { roundRect(-5, -16, 5, -9, 2, Col(0.55f, 0.75f, 0.88f)); line(5, -12, 11, -8, 1.8f, Col(0.55f, 0.75f, 0.88f)); }
    if (lk.prop == 5) { line(2, -2, 5, -26, 2.2f, Col(0.55f, 0.36f, 0.20f)); }
    glPopMatrix();
    if (lk.prop == 4)                                                                   // ball
    {
        float bh = std::fabs(std::sin(g_t * 4.0f + c.phase)) * 20.0f;
        circle(16, 8 + bh, 4.6f, Col(0.92f, 0.30f, 0.30f)); ring(16, 8 + bh, 1.5f, 2.2f, Col(1, 1, 1, 0.8f));
    }
    // head
    float hy = 42 + breath;
    glPushMatrix(); glTranslatef(0, hy, 0); glRotatef(std::sin(t * 0.8f) * 3.0f + (worried ? std::sin(g_t * 3.0f) * 5.0f : 0.0f), 0, 0, 1);
    if (lk.kind == K_HUMAN)
    {
        circle(0, 0, 9.5f, lk.skin);
        if (id == C_OLDMAN) { circle(0, 4, 9.8f, lk.hair); ellipse(0, -1, 9, 7, lk.skin); ellipse(0, -8, 6, 3.5f, lk.hair); }  // white hair + moustache
        else { ellipse(0, 5, 10, 6, lk.hair); if (id == C_FLORIST) circle(-9, 0, 4.5f, lk.hair); }
        circle(-6.5f, -2.5f, 2.0f, Col(1.0f, 0.62f, 0.62f, 0.5f));
        circle(6.5f, -2.5f, 2.0f, Col(1.0f, 0.62f, 0.62f, 0.5f));
        if (id == C_FLORIST) { circle(-6, 9, 2.4f, Col(1.0f, 0.55f, 0.65f)); circle(-2, 11, 2.0f, Col(1.0f, 0.85f, 0.4f)); }
    }
    else
    {
        float ex = (lk.kind == K_BEAR) ? 7.5f : 5.5f;
        float ey = (lk.kind == K_CAT) ? 10.5f : 8.5f;
        if (lk.kind == K_CAT) { tri(-9, 5, -3, 9, -9, 15, lk.skin); tri(9, 5, 3, 9, 9, 15, lk.skin); tri(-7, 7, -4, 9, -7, 12, lk.accent); tri(7, 7, 4, 9, 7, 12, lk.accent); }
        else { circle(-ex - 1, ey, 4.4f, lk.skin); circle(ex + 1, ey, 4.4f, lk.skin); circle(-ex - 1, ey, 2.2f, lk.accent); circle(ex + 1, ey, 2.2f, lk.accent); }
        circle(0, 0, 10, lk.skin);
        ellipse(1.5f, -3.5f, 6, 4.4f, lk.accent);                // muzzle
        circle(5.2f, -2.2f, 1.6f, Col(0.25f, 0.14f, 0.12f));      // nose
        if (lk.kind == K_SQUIRREL) rect(1.4f, -8, 3.2f, -5, Col(1, 1, 1));     // buck tooth
    }
    eyes(0.5f, 2.2f, 3.8f, 1.5f, c.phase + 1.0f);
    mouth(0.8f, -5.8f, c.talk);
    if (lk.prop == 3)                                           // chef hat
    {
        rect(-8, 6, 8, 10, Col(1, 1, 1)); circle(-5, 14, 5.5f, Col(1, 1, 1)); circle(5, 14, 5.5f, Col(1, 1, 1)); circle(0, 17, 6.2f, Col(1, 1, 1));
    }
    glPopMatrix();
    glPopMatrix();
}

// ------------------------------------------------------------
// Portraits for the dialogue panel (heads only)
// ------------------------------------------------------------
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
        circle(-9, 18, 5, Col(0.7f, 0.88f, 0.96f, 0.8f)); circle(9, 18, 5, Col(0.7f, 0.88f, 0.96f, 0.8f));
    }
    else
    {
        tri(-24, 10, -10, 16, -24, 34, Col(0.42f, 0.28f, 0.18f)); tri(24, 10, 10, 16, 24, 34, Col(0.42f, 0.28f, 0.18f));
        circle(0, 0, 27, Col(0.55f, 0.38f, 0.24f));
        ellipse(0, -3, 21, 19, Col(0.96f, 0.88f, 0.70f));
        circle(-10, 4, 10.5f, Col(1.0f, 0.98f, 0.90f)); circle(10, 4, 10.5f, Col(1.0f, 0.98f, 0.90f));
        circle(-10, 4, 5.4f, Col(0.95f, 0.75f, 0.2f)); circle(10, 4, 5.4f, Col(0.95f, 0.75f, 0.2f));
        circle(-10, 4, 2.6f, Col(0.12f, 0.08f, 0.05f)); circle(10, 4, 2.6f, Col(0.12f, 0.08f, 0.05f));
        ring(-10, 4, 10.5f, 12.4f, Col(0.90f, 0.70f, 0.24f)); ring(10, 4, 10.5f, 12.4f, Col(0.90f, 0.70f, 0.24f));
        tri(-4, -4, 4, -4, 0, -15, Col(0.96f, 0.62f, 0.18f));
    }
    glPopMatrix();
}

// ------------------------------------------------------------
// birds: perched while the clock is broken, flying once the village lives
// ------------------------------------------------------------
static void birdShape(float x, float y, float s, int dir, float flap, float pose)
{
    // pose 0 = perched (wings folded), 1 = flying
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(dir * s, s, 1);
    Col body(0.98f, 0.97f, 0.95f), wing(0.55f, 0.68f, 0.92f);
    float up = lerp(-20.0f, 20.0f + 70.0f * flap, pose);
    tri(-6, 1, -14, 3, -13, -2, wing);
    paperShadow(1.2f, -1.2f, 0.18f);
    ellipse(0, 0, 7, 4.2f, body);
    circle(6, 1.8f, 3.1f, body);
    noShadow();
    tri(8.5f, 2.4f, 12.5f, 1.0f, 8.5f, 0.2f, Col(1.0f, 0.65f, 0.2f));
    circle(6.9f, 2.5f, 0.8f, Col(0.2f, 0.12f, 0.08f));
    leafShape(-2, 1, 11, 7, up, wing);
    glPopMatrix();
}

static float g_birdX[6] = { 0, 0, 0, 0, 0, 0 }, g_birdY[6] = { 0, 0, 0, 0, 0, 0 };

void drawBirds()
{
    struct B { float px, py, cx, cy, rx, ry, sp, ph; };
    static const B b[6] = {
        { 470, 497, 320, 470, 220, 34, 0.55f, 0.0f }, { 532, 497, 640, 500, 250, 28, 0.42f, 1.7f },
        { 165, 405, 250, 520, 200, 24, 0.50f, 3.1f }, { 396, 356, 480, 450, 260, 30, 0.38f, 4.4f },
        { 606, 362, 700, 470, 180, 36, 0.60f, 2.2f }, { 568, 290, 560, 540, 300, 20, 0.35f, 5.3f } };
    float L_ = life();
    for (int i = 0; i < 6; i++)
    {
        float take = smooth(clamp01(L_ * 1.6f - i * 0.12f));
        float a = g_t * b[i].sp + b[i].ph;
        float fx = b[i].cx + std::cos(a) * b[i].rx, fy = b[i].cy + std::sin(a * 1.7f) * b[i].ry;
        float dirx = -std::sin(a) * b[i].rx;
        int dir = (dirx >= 0) ? 1 : -1;
        float x = lerp(b[i].px, fx, take), y = lerp(b[i].py, fy, take) + (1.0f - take) * 0.0f;
        float flap = std::sin(g_t * (9.0f + i) + i);
        float hop = g_birdHop[i] > 0 ? 1.0f - g_birdHop[i] / 0.9f : -1.0f;      // 0..1 while startled
        if (hop >= 0)
        {
            y += std::sin(hop * PI) * 34.0f;
            x += (i % 2 ? -1 : 1) * hop * 10.0f;
            flap = std::sin(g_t * 34.0f);
            take = std::max(take, std::sin(hop * PI));
        }
        g_birdX[i] = x; g_birdY[i] = y;
        if (take < 0.02f) birdShape(x, y + std::sin(g_t * 1.3f + i) * 0.4f, 1.05f, (i % 2) ? -1 : 1, 0, 0);
        else birdShape(x, y, 1.1f, dir, flap, take);
    }
}

bool pokeBird(float x, float y, bool react)
{
    for (int i = 0; i < 6; i++)
        if (std::hypot(x - g_birdX[i], y - g_birdY[i]) < 17.0f)
        {
            if (react)
            {
                g_birdHop[i] = 0.9f;
                audio::play(audio::SFX_FLAP);
                village_fx::sparkleBurst(g_birdX[i], g_birdY[i], 8, false);
            }
            return true;
        }
    return false;
}

// ------------------------------------------------------------
// hit test, drawing order
// ------------------------------------------------------------
int hitTest(float x, float y)
{
    int best = -1; float bestY = 1e9f;
    for (int i = 0; i < C_COUNT; i++)
    {
        const Char& c = g_c[i];
        float h = 52 * c.scale;
        float hx = c.x, hy = c.y + h * 0.5f;
        float rx = (i == C_FLICK ? 42 : 20) * c.scale + 4, ry = h * 0.62f;
        if (i == C_PIP) { rx = 26; ry = 40; }
        if (inEllipse(x, y, hx, hy, rx, ry) && c.y < bestY) { best = i; bestY = c.y; }
    }
    return best;
}

static void drawBubble(const Char& c)
{
    if (c.sayT <= 0.0f || c.say.empty()) return;
    float a = clamp01(c.sayT / 0.4f);
    std::vector<std::string> lines = wrapText(c.say, GLUT_BITMAP_HELVETICA_12, 150);
    float w = 0;
    for (size_t i = 0; i < lines.size(); i++) w = (float)textWidth(lines[i], GLUT_BITMAP_HELVETICA_12) > w ? (float)textWidth(lines[i], GLUT_BITMAP_HELVETICA_12) : w;
    float h = 8 + lines.size() * 15;
    float x = c.x, y = c.y + 62 * c.scale + 12;
    if (x - w / 2 - 8 < L + 4) x = L + 4 + w / 2 + 8;
    if (x + w / 2 + 8 > R - 4) x = R - 4 - w / 2 - 8;
    panel(x - w / 2 - 8, y, x + w / 2 + 8, y + h + 4, Col(1.0f, 0.98f, 0.90f, a), Col(0.62f, 0.42f, 0.22f, a));
    tri(c.x - 5, y + 1, c.x + 5, y + 1, c.x, y - 9, Col(1.0f, 0.98f, 0.90f, a));
    float ly = y + h - 8;
    for (size_t i = 0; i < lines.size(); i++, ly -= 15)
        textCentered(x, ly, lines[i], GLUT_BITMAP_HELVETICA_12, Col(0.32f, 0.18f, 0.10f, a));
}

void drawAll()
{
    // back to front by ground line (higher y = farther away)
    int order[C_COUNT];
    for (int i = 0; i < C_COUNT; i++) order[i] = i;
    for (int i = 0; i < C_COUNT; i++)
        for (int j = i + 1; j < C_COUNT; j++)
            if (g_c[order[j]].y > g_c[order[i]].y) { int t = order[i]; order[i] = order[j]; order[j] = t; }
    float cheer = g_cheer;
    for (int k = 0; k < C_COUNT; k++)
    {
        int id = order[k];
        const Char& c = g_c[id];
        float jump = 0;
        if (cheer > 0.01f) jump = std::fabs(std::sin(g_t * 5.5f + id * 0.9f)) * 14.0f * cheer;
        if (c.mood == M_HAPPY) jump += std::fabs(std::sin(c.moodT * 9.0f)) * 12.0f;
        if (c.mood == M_SURPRISE) jump += std::sin(clamp01(c.moodT / 0.4f) * PI) * 16.0f;
        if (id == C_FLICK) chara::drawFlick(c.x, c.y, c.scale, (int)c.dir, c.walk, jump, c.talk);
        else if (id == C_PIP) chara::drawPip(c.x, c.y, c.scale, (int)c.dir, c.walk != 0 ? std::fabs(std::sin(c.walk)) : 0.0f, jump, c.talk);
        else if (id == C_TOCK) drawTock(c, jump);
        else if (id == C_OWL) drawOwl(c, jump);
        else drawVillager(id, jump);
        moodIcon(c, c.y + 62 * c.scale + jump);
    }
    for (int k = 0; k < C_COUNT; k++) drawBubble(g_c[order[k]]);
}

// Professor Owl for other chapters' ending scenes (draws with the caller's clock; Chapter 2 state untouched)
void drawOwlAt(float x, float y, float scale, int dir, float jump, bool happy, float time)
{
    Char c;
    c.x = c.homeX = x; c.y = y; c.dir = dir >= 0 ? 1.0f : -1.0f; c.walk = 0; c.scale = scale;
    c.mood = happy ? M_HAPPY : M_IDLE; c.moodT = c.moodDur = 0; c.talk = 0; c.sayT = 0; c.phase = 0;
    float keep = g_t; g_t = time;
    drawOwl(c, jump);
    g_t = keep;
}
} // namespace village_chara
