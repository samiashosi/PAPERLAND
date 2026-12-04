#include <GL/freeglut.h>
#include <cmath>

#include "chapters/chapter3/castle_rooms.h"
#include "chapters/chapter3/castle_characters.h"
#include "chapters/chapter3/castle_dialogue.h"
#include "chapters/chapter3/castle_effects.h"
#include "chapters/chapter3/castle_layout.h"
#include "chapters/chapter3/castle_objects.h"
#include "chapters/chapter3/castle_puzzles.h"
#include "chapters/chapter3/castle_state.h"
#include "shared/audio.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle;

namespace castle_rooms
{
static const float XL = -320.0f, XR = 1320.0f;
static float g_t = 0.0f;
static float lightK() { return clamp01(st().light + 0.6f * st().awaken + 0.6f * st().transform); }

// ---- hall state ----
static float g_wake = 0.0f, g_wakeTarget = 0.0f;
static int   g_expr = 0; static float g_exprT = 0.0f;
static int   g_lordExpr = 0, g_ladyExpr = 0; static float g_lordT = 0.0f, g_ladyT = 0.0f;
static float g_chairX = 600.0f, g_chairTarget = 600.0f, g_chairHop = 0.0f;
static float g_fireJ = -1.0f, g_mirW = 0.0f, g_clockSpin = 0.0f, g_chand = 0.0f;
static int   g_chairClicks = 0;
// ---- library state ----
static float g_clueOpen[3], g_chatty = 0.0f, g_dusty = 0.0f, g_mouse = 0.0f, g_shelf = 0.0f, g_shelfTarget = 0.0f;
static int   g_follow = -1; static float g_fx = 500, g_fy = 300;
static float g_bonk = -1.0f, g_bonkX = 0, g_bonkY = 0;
static int   g_followClicks = 0;
// ---- tower state ----
static float g_flip = 0.0f, g_furn = 0.0f, g_pendKick = 0.0f;
// ---- fragments ----
static bool  g_fragShown[3];

void init()
{
    g_t = 0; g_wake = g_wakeTarget = 0; g_expr = 0; g_exprT = 0; g_lordExpr = g_ladyExpr = 0; g_lordT = g_ladyT = 0;
    g_chairX = g_chairTarget = 600; g_chairHop = 0; g_fireJ = -1; g_mirW = 0; g_clockSpin = 0; g_chand = 0; g_chairClicks = 0;
    for (int i = 0; i < 3; i++) { g_clueOpen[i] = 0; g_fragShown[i] = false; }
    g_chatty = g_dusty = g_mouse = g_shelf = g_shelfTarget = 0; g_follow = -1; g_bonk = -1; g_followClicks = 0;
    g_flip = 0; g_furn = 0;
}

static void dec(float& v, float dt, float rate = 1.0f) { if (v > 0) { v -= dt * rate; if (v < 0) v = 0; } }

void update(float dt)
{
    g_t += dt;
    g_wake += (g_wakeTarget - g_wake) * clamp01(dt * 3.0f);
    dec(g_exprT, dt); if (g_exprT <= 0 && g_expr != 0 && g_wake > 0.9f) g_expr = 0;
    dec(g_lordT, dt); if (g_lordT <= 0) g_lordExpr = 0;
    dec(g_ladyT, dt); if (g_ladyT <= 0) g_ladyExpr = 0;
    g_chairX += (g_chairTarget - g_chairX) * clamp01(dt * 4.0f);
    dec(g_chairHop, dt, 2.0f);
    if (g_fireJ >= 0) { g_fireJ += dt / 1.1f; if (g_fireJ > 1.0f) g_fireJ = -1; }
    dec(g_mirW, dt); dec(g_clockSpin, dt, 0.6f); dec(g_chand, dt, 0.35f);
    for (int i = 0; i < 3; i++) dec(g_clueOpen[i], dt);
    dec(g_chatty, dt); dec(g_dusty, dt, 1.2f); dec(g_mouse, dt, 0.28f);
    g_shelf += (g_shelfTarget - g_shelf) * clamp01(dt * 3.0f);
    if (g_bonk >= 0) { g_bonk += dt; if (g_bonk > 1.3f) g_bonk = -1; }
    dec(g_furn, dt, 1.5f); dec(g_pendKick, dt);
    // a floating book that follows a hero
    float tx = g_follow >= 0 ? castle_chara::posX(g_follow) + 28 : 590.0f;
    float ty = g_follow >= 0 ? castle_chara::posY(g_follow) + 110 + std::sin(g_t * 3.0f) * 6.0f : 360.0f;
    g_fx += (tx - g_fx) * clamp01(dt * 3.0f); g_fy += (ty - g_fy) * clamp01(dt * 3.0f);
}

void wakePortrait() { g_wakeTarget = 1.0f; g_expr = 1; g_exprT = 1.6f; }
void chairFlee(float fromX)
{
    g_chairTarget = fromX < g_chairX ? std::min(g_chairX + 120.0f, 740.0f) : std::max(g_chairX - 120.0f, 420.0f);
    if (std::fabs(g_chairTarget - g_chairX) < 20) g_chairTarget = g_chairX < 600 ? 700.0f : 440.0f;
    g_chairHop = 1.0f;
    audio::play(audio::SFX_BOING);
}
void setRiddleExpression(int e) { g_expr = e; g_exprT = 1.8f; }
void showFragment(int i, bool on) { if (i >= 0 && i < 3) g_fragShown[i] = on; }
void setGravity(float f) { g_flip = f; }
float gravity() { return g_flip; }
void beginFlip() { glPushMatrix(); glTranslatef(500, 343, 0); glRotatef(g_flip, 0, 0, 1); glTranslatef(-500, -343, 0); }
void endFlip() { glPopMatrix(); }
void bookFollow(int hero) { g_follow = hero; }
void clueOpen(int i) { if (i >= 0 && i < 3) g_clueOpen[i] = 1.6f; }
void bookHitsFlick(float x, float y) { g_bonk = 0; g_bonkX = x; g_bonkY = y; }

void fragmentPos(int i, float& x, float& y)
{
    if (i == 0) { x = 525; y = 410 + 40 * castle_pz::p1Open() + std::sin(g_t * 3) * 3; }
    else if (i == 1) { x = 500; y = 262 + std::sin(g_t * 3) * 5; }
    else { x = 790; y = 290 + std::sin(g_t * 3) * 4; }
}
void drawFragments(int room)
{
    for (int i = 0; i < 3; i++)
    {
        if (!g_fragShown[i] || st().fragment[i]) continue;
        if ((i == 0 && room != RM_HALL) || (i == 1 && room != RM_LIBRARY) || (i == 2 && room != RM_TOWER)) continue;
        float x, y; fragmentPos(i, x, y);
        castle_obj::drawFragment(x, y, 1.5f, std::sin(g_t * 2 + i) * 8, 1.0f);
    }
}

// ------------------------------------------------------------
// shared drawing
// ------------------------------------------------------------
static void brickWall(float x1, float y1, float x2, float y2, const Col& c, float rowH = 26.0f, float brickW = 56.0f)
{
    Col d = withA(shade(c, 0.72f), 0.45f);
    int row = 0;
    for (float y = y1; y < y2; y += rowH, row++)
    {
        line(x1, y, x2, y, 1.3f, d);
        for (float x = x1 + (row % 2 ? brickW / 2 : 0); x < x2; x += brickW) line(x, y, x, std::min(y + rowH, y2), 1.3f, d);
    }
}

static void archDoor(float cx, float w, float h, float openAmt, bool glowing, bool locked, const Col& wood)
{
    float x1 = cx - w / 2, x2 = cx + w / 2, y0 = FLOOR_TOP;
    float top = y0 + h - w / 2;
    rect(x1 - 7, y0, x2 + 7, top, shade(wood, 0.55f)); dome(cx, top, w / 2 + 7, w / 2 + 7, shade(wood, 0.55f));
    // interior (what you see through the open door)
    Col in = glowing ? Col(1.0f, 0.88f, 0.5f) : Col(0.12f, 0.08f, 0.16f);
    rect(x1, y0, x2, top, in); dome(cx, top, w / 2, w / 2, in);
    if (glowing && openAmt > 0.05f) glow(cx, y0 + h * 0.45f, w * 1.2f, Col(1.0f, 0.88f, 0.5f, 0.45f * openAmt));
    // the door leaf swings open (narrows towards the hinge)
    float leaf = (1.0f - openAmt * 0.85f);
    rect(x1, y0, x1 + w * leaf, top, wood); 
    glPushMatrix(); glTranslatef(x1, top, 0); glScalef(leaf, 1, 1); dome(w / 2, 0, w / 2, w / 2, wood); glPopMatrix();
    for (int i = 1; i < 3; i++) line(x1 + w * leaf * i / 3.0f, y0 + 4, x1 + w * leaf * i / 3.0f, top + 4, 1.5f, shade(wood, 0.7f));
    circle(x1 + w * leaf - 9, y0 + h * 0.38f, 3.4f, Col(0.95f, 0.78f, 0.3f));
    if (locked) { roundRect(cx - 7, y0 + h * 0.46f, cx + 7, y0 + h * 0.46f + 11, 2, Col(0.7f, 0.7f, 0.78f)); ring(cx, y0 + h * 0.46f + 13, 4, 6.5f, Col(0.7f, 0.7f, 0.78f)); }
}

static void bigPortraitFrame(float cx, float cy, float w, float h, const Col& gold)
{
    roundRect(cx - w / 2 - 8, cy - h / 2 - 8, cx + w / 2 + 8, cy + h / 2 + 8, 5, shade(gold, 0.7f));
    roundRect(cx - w / 2 - 5, cy - h / 2 - 5, cx + w / 2 + 5, cy + h / 2 + 5, 4, gold);
    rect(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, Col(0.08f, 0.06f, 0.12f));
}

// ------------------------------------------------------------
// HALL OF IMPOSSIBLE THINGS
// ------------------------------------------------------------
static void paintScene(int id, float w, float h, float glowK)
{
    float hw = w / 2, hh = h / 2;
    if (id == 0)            // a bird on a branch
    {
        rectGrad(-hw, -hh, hw, hh, Col(0.78f, 0.90f, 1.0f), Col(0.45f, 0.72f, 0.95f));
        circle(-hw + 14, hh - 14, 9, Col(1.0f, 0.95f, 0.7f));
        float br[] = { -hw, -6, -12, -2, hw, 6 };
        ribbonTaper(br, 3, 7, 4, Col(0.45f, 0.30f, 0.20f));
        for (int i = 0; i < 4; i++) circle(-hw + 12 + i * 12, -2 + (i % 2) * 8, 7, Col(0.35f, 0.65f, 0.35f));
        float by = 6 + std::fabs(std::sin(g_t * 2.2f)) * 2;
        ellipse(6, by + 5, 12, 9, Col(0.82f, 0.38f, 0.28f)); circle(16, by + 14, 7, Col(0.88f, 0.42f, 0.30f));
        tri(22, by + 14, 28, by + 12, 22, by + 10, Col(1.0f, 0.75f, 0.2f)); circle(18, by + 16, 1.6f, Col(0.1f, 0.1f, 0.1f));
        tri(-6, by + 6, -20, by + 1, -4, by + 11, Col(0.62f, 0.28f, 0.22f));
    }
    else if (id == 1)       // moon over a lake
    {
        rectGrad(-hw, -hh, hw, hh, Col(0.10f, 0.12f, 0.30f), Col(0.20f, 0.18f, 0.45f));
        rectGrad(-hw, -hh, hw, -hh + h * 0.38f, Col(0.12f, 0.25f, 0.50f), Col(0.22f, 0.36f, 0.62f));
        circle(0, hh - 22, 12, Col(1.0f, 0.97f, 0.82f)); glow(0, hh - 22, 30, Col(1.0f, 0.95f, 0.7f, 0.4f));
        for (int i = 0; i < 6; i++) circle(-hw + 8 + i * 12, hh - 10 - (i % 3) * 8, 1.2f, Col(1, 1, 0.9f, 0.8f));
        for (int i = 0; i < 5; i++) { float ww = 18 - i * 2.5f; line(-ww, -hh + 12 + i * 5, ww, -hh + 12 + i * 5, 1.8f, Col(1.0f, 0.95f, 0.75f, 0.5f - i * 0.07f)); }
        tri(-hw, -hh + h * 0.38f, -hw + 28, -hh + h * 0.38f, -hw, -hh + h * 0.38f + 20, Col(0.12f, 0.10f, 0.22f));
    }
    else                    // a flower opening in sunlight
    {
        rectGrad(-hw, -hh, hw, hh, Col(1.0f, 0.88f, 0.55f), Col(1.0f, 0.97f, 0.82f));
        float sunR = 10 + 2 * std::sin(g_t * 2);
        glow(hw - 14, hh - 14, 40, Col(1.0f, 0.9f, 0.4f, 0.55f));
        circle(hw - 14, hh - 14, sunR, Col(1.0f, 0.82f, 0.25f));
        for (int i = 0; i < 8; i++) { float a = i * 0.785f + g_t * 0.5f; line(hw - 14 + std::cos(a) * 15, hh - 14 + std::sin(a) * 15, hw - 14 + std::cos(a) * 22, hh - 14 + std::sin(a) * 22, 2, Col(1.0f, 0.82f, 0.25f)); }
        line(0, -hh, 0, -6, 4, Col(0.30f, 0.62f, 0.32f));
        leafShape(-4, -hh + 18, 18, 8, 150, Col(0.35f, 0.70f, 0.35f));
        float open = 0.55f + 0.45f * std::sin(g_t * 1.1f) * std::sin(g_t * 1.1f);
        for (int i = 0; i < 8; i++) { float a = i * 0.785f; circle(std::cos(a) * 12 * open, 4 + std::sin(a) * 12 * open, 8, Col(1.0f, 0.55f + 0.04f * i, 0.72f)); }
        circle(0, 4, 6, Col(1.0f, 0.85f, 0.25f));
        if (glowK > 0) glow(0, 4, 40, Col(1.0f, 0.9f, 0.5f, 0.6f * glowK));
    }
}

static void faceOval(float cx, float cy, float rx, float ry, int expr, bool lady, float seedT)
{
    Col gold(0.88f, 0.70f, 0.28f);
    ellipse(cx, cy, rx + 7, ry + 7, shade(gold, 0.7f)); ellipse(cx, cy, rx + 4, ry + 4, gold);
    ellipse(cx, cy, rx, ry, lady ? Col(0.40f, 0.26f, 0.44f) : Col(0.26f, 0.34f, 0.42f));
    glPushMatrix(); glTranslatef(cx, cy, 0); glScalef(rx / 20.0f, ry / 28.0f, 1);
    ellipse(0, -2, 12, 15, Col(0.96f, 0.82f, 0.68f));
    if (lady) { ellipse(0, 12, 17, 12, Col(0.55f, 0.30f, 0.20f)); circle(-12, 0, 8, Col(0.55f, 0.30f, 0.20f)); circle(12, 0, 8, Col(0.55f, 0.30f, 0.20f)); ellipse(0, -2, 12, 15, Col(0.96f, 0.82f, 0.68f)); }
    else { ellipse(0, 12, 15, 9, Col(0.85f, 0.85f, 0.9f)); }
    bool blink = std::fmod(g_t + seedT, 4.0f) < 0.15f;
    float ey = expr == 2 ? 0 : 1;
    if (blink) { line(-7, 3, -3, 3, 1.5f, Col(0.2f, 0.1f, 0.1f)); line(3, 3, 7, 3, 1.5f, Col(0.2f, 0.1f, 0.1f)); }
    else { circle(-5, 3, 2.2f + (expr == 1 ? 1.0f : 0.0f), Col(0.15f, 0.08f, 0.08f)); circle(5, 3, 2.2f + (expr == 1 ? 1.0f : 0.0f), Col(0.15f, 0.08f, 0.08f)); }
    if (expr == 2) { line(-9, 8 + ey, -2, 5, 2, Col(0.2f, 0.1f, 0.1f)); line(9, 8 + ey, 2, 5, 2, Col(0.2f, 0.1f, 0.1f)); }   // angry brows
    float mu[8]; for (int i = 0; i < 4; i++) { float t = i / 3.0f; mu[i * 2] = -5 + t * 10; mu[i * 2 + 1] = -7 + (expr == 3 ? 1 : (expr == 2 ? -1 : 0)) * std::sin(t * PI) * 3 * (expr == 2 ? -1 : 1) + (expr == 1 ? 0 : 0); }
    if (expr == 1) ellipse(0, -8, 3, 3.5f, Col(0.4f, 0.1f, 0.1f)); else ribbon(mu, 4, 1.6f, Col(0.5f, 0.2f, 0.2f));
    glPopMatrix();
}

static void riddlePortrait(float cx, float cy)
{
    Col gold(0.92f, 0.74f, 0.30f);
    bigPortraitFrame(cx, cy, 80, 108, gold);
    glPushMatrix(); glTranslatef(cx, cy, 0);
    rectGrad(-40, -54, 40, 54, Col(0.30f, 0.20f, 0.40f), Col(0.50f, 0.36f, 0.58f));
    ellipse(0, -34, 36, 26, Col(0.22f, 0.30f, 0.55f));                       // coat
    rect(-8, -22, 8, -10, Col(0.96f, 0.82f, 0.68f));
    ellipse(0, 8, 24, 30, Col(0.96f, 0.82f, 0.68f));                          // face
    ellipse(0, 36, 30, 14, Col(0.88f, 0.88f, 0.94f)); circle(-24, 20, 11, Col(0.88f, 0.88f, 0.94f)); circle(24, 20, 11, Col(0.88f, 0.88f, 0.94f));   // wig
    ellipse(0, 8, 24, 30, Col(0.96f, 0.82f, 0.68f));
    ellipse(0, 30, 24, 8, Col(0.88f, 0.88f, 0.94f));
    float talk = castle_chara::speaker() == castle_chara::C_PORTRAIT ? std::fabs(std::sin(g_t * 13)) : 0.0f;
    bool asleep = g_wake < 0.4f;
    bool blink = !asleep && std::fmod(g_t, 3.7f) < 0.14f;
    float ex = 9, ey = 14;
    if (asleep || blink) { line(-ex - 5, ey, -ex + 5, ey, 2, Col(0.2f, 0.1f, 0.1f)); line(ex - 5, ey, ex + 5, ey, 2, Col(0.2f, 0.1f, 0.1f)); }
    else
    {
        float er = g_expr == 1 ? 6.0f : 4.4f;
        circle(-ex, ey, er, Col(1, 1, 1)); circle(ex, ey, er, Col(1, 1, 1));
        float look = std::sin(g_t * 0.8f) * 1.5f;
        circle(-ex + look, ey, 2.4f, Col(0.15f, 0.08f, 0.08f)); circle(ex + look, ey, 2.4f, Col(0.15f, 0.08f, 0.08f));
    }
    if (g_expr == 2) { line(-ex - 7, ey + 9, -ex + 5, ey + 5, 2.5f, Col(0.3f, 0.15f, 0.1f)); line(ex + 7, ey + 9, ex - 5, ey + 5, 2.5f, Col(0.3f, 0.15f, 0.1f)); }
    else line(-ex - 6, ey + 8 + (g_expr == 1 ? 3 : 0), -ex + 5, ey + 9 + (g_expr == 1 ? 3 : 0), 2, Col(0.5f, 0.4f, 0.4f)), line(ex + 6, ey + 8 + (g_expr == 1 ? 3 : 0), ex - 5, ey + 9 + (g_expr == 1 ? 3 : 0), 2, Col(0.5f, 0.4f, 0.4f));
    circle(0, 4, 3, Col(0.92f, 0.65f, 0.55f));                                // nose
    if (asleep) { ellipse(0, -8, 5, 1.6f, Col(0.5f, 0.2f, 0.2f)); textCentered(24, 38, "z", GLUT_BITMAP_HELVETICA_18, Col(0.9f, 0.9f, 1.0f, 0.6f + 0.4f * std::sin(g_t * 3))); }
    else if (talk > 0.05f || g_expr == 1) ellipse(0, -8, 6, 2 + 5 * (g_expr == 1 ? 1.0f : talk), Col(0.45f, 0.12f, 0.12f));
    else if (g_expr == 2) { float m[6] = { -7, -11, 0, -8, 7, -11 }; ribbon(m, 3, 2.4f, Col(0.5f, 0.2f, 0.2f)); }
    else { float m[6] = { -7, -8, 0, g_expr == 3 ? -13.0f : -10.0f, 7, -8 }; ribbon(m, 3, 2.2f, Col(0.5f, 0.2f, 0.2f)); }
    glPopMatrix();
}

static void grandClock(float cx)
{
    Col wood(0.45f, 0.28f, 0.20f), gold(0.92f, 0.74f, 0.30f);
    float x1 = cx - 30, x2 = cx + 30;
    paperShadow(3, -3, 0.25f);
    rect(x1 - 6, FLOOR_TOP, x2 + 6, FLOOR_TOP + 14, shade(wood, 0.8f));
    rect(x1, FLOOR_TOP + 14, x2, 372, wood);
    dome(cx, 372, 36, 40, shade(wood, 1.1f));
    noShadow();
    rect(x1 + 8, 238, x2 - 8, 336, Col(0.12f, 0.08f, 0.14f));
    float sw = std::sin(g_t * 2.2f + g_clockSpin * 6) * (0.5f + g_clockSpin);
    line(cx, 336, cx + sw * 14, 258, 2, gold); circle(cx + sw * 14, 258, 9, gold);
    circle(cx, 388, 25, Col(0.99f, 0.96f, 0.85f)); ring(cx, 388, 25, 29, gold);
    for (int i = 0; i < 12; i++) { float a = i * 0.5236f; line(cx + std::cos(a) * 20, 388 + std::sin(a) * 20, cx + std::cos(a) * 23, 388 + std::sin(a) * 23, 1.6f, Col(0.3f, 0.2f, 0.1f)); }
    float m = g_t * 25.0f + g_clockSpin * 720.0f;
    line(cx, 388, cx + std::cos(-m * 0.01745f + 1.57f) * 20, 388 + std::sin(-m * 0.01745f + 1.57f) * 20, 1.8f, Col(0.2f, 0.12f, 0.08f));
    line(cx, 388, cx + std::cos(-m * 0.001454f + 0.8f) * 13, 388 + std::sin(-m * 0.001454f + 0.8f) * 13, 2.6f, Col(0.2f, 0.12f, 0.08f));
    circle(cx, 388, 3, gold);
}

static void chandelier(bool calm)
{
    float swing = calm ? 0.0f : (std::sin(g_t * 0.9f) * 5.0f + std::sin(g_t * 2.3f) * g_chand * 9.0f);
    float bob = calm ? 0 : std::sin(g_t * 1.3f) * 4.0f;
    glPushMatrix(); glTranslatef(470, 586, 0); glRotatef(swing, 0, 0, 1); glTranslatef(-470, -586, 0);
    line(470, 586, 470, 534 + bob, 3, Col(0.7f, 0.6f, 0.3f));
    Col gold(0.95f, 0.78f, 0.32f);
    ellipse(470, 520 + bob, 62, 11, gold); ellipse(470, 524 + bob, 62, 6, shade(gold, 0.75f));
    for (int i = 0; i < 5; i++)
    {
        float x = 470 - 52 + i * 26;
        rect(x - 2.5f, 526 + bob, x + 2.5f, 542 + bob, Col(1.0f, 0.97f, 0.88f));
        float fl = std::sin(g_t * 9 + i * 2) * 1.5f;
        glow(x, 550 + bob, 18, Col(1.0f, 0.82f, 0.4f, 0.35f));
        ellipse(x + fl * 0.3f, 548 + bob, 3, 6 + fl, Col(1.0f, 0.75f, 0.2f));
        line(x, 510 + bob, x, 494 + bob - (i % 2) * 6, 1.4f, Col(0.85f, 0.92f, 1.0f, 0.8f)); circle(x, 492 + bob - (i % 2) * 6, 3, Col(0.85f, 0.95f, 1.0f, 0.9f));
    }
    glPopMatrix();
}

static void chair(float x, float hop)
{
    float y = ROOM_HERO_Y - 2 + std::sin(clamp01(hop) * PI) * 22;
    Col wood(0.45f, 0.28f, 0.2f), cush(0.78f, 0.22f, 0.32f);
    ellipse(x, ROOM_HERO_Y - 6, 26, 5, Col(0, 0, 0, 0.2f));
    paperShadow(2, -2, 0.25f);
    rect(x - 24, y + 4, x - 18, y + 32, wood); rect(x + 18, y + 4, x + 24, y + 32, wood);               // legs
    rect(x - 26, y + 32, x + 24, y + 42, shade(wood, 1.1f));                                           // seat frame
    rect(x - 22, y + 42, x + 22, y + 52, cush);
    rect(x - 26, y + 42, x - 17, y + 100, wood);                                                       // back
    rect(x - 24, y + 62, x - 19, y + 96, cush);
    noShadow();
}

static void sideTable(float x)
{
    Col wood(0.46f, 0.30f, 0.22f);
    rect(x - 4, 114, x + 4, 160, wood); ellipse(x, 160, 36, 8, shade(wood, 1.1f)); rect(x - 22, 106, x + 22, 114, shade(wood, 0.8f));
    // vase with a flower
    rect(x - 6, 168, x + 6, 192, Col(0.3f, 0.55f, 0.75f)); ellipse(x, 192, 8, 3, Col(0.2f, 0.4f, 0.6f));
    line(x, 192, x + 3, 218, 2, Col(0.3f, 0.6f, 0.3f)); circle(x + 3, 220, 7, Col(1.0f, 0.5f, 0.7f)); circle(x + 3, 220, 3, Col(1.0f, 0.88f, 0.3f));
}

static void fireplace(float cx)
{
    Col stoneC(0.55f, 0.50f, 0.58f);
    rect(cx - 62, FLOOR_TOP, cx + 62, 302, stoneC);
    brickWall(cx - 62, FLOOR_TOP, cx + 62, 302, stoneC, 14, 24);
    rect(cx - 72, 302, cx + 72, 314, shade(stoneC, 1.15f));
    rect(cx - 40, FLOOR_TOP, cx + 40, 268, Col(0.08f, 0.05f, 0.08f)); dome(cx, 268, 40, 16, Col(0.08f, 0.05f, 0.08f));
    float hot = 1.0f;
    glow(cx, 235, 80, Col(1.0f, 0.55f, 0.2f, 0.3f * hot));
    for (int i = 0; i < 4; i++)
    {
        float fl = std::sin(g_t * (8 + i) + i) * 4;
        Col c = i % 2 ? Col(1.0f, 0.55f, 0.15f) : Col(1.0f, 0.78f, 0.25f);
        tri(cx - 32 + i * 21 - 12, FLOOR_TOP + 4, cx - 32 + i * 21 + 12, FLOOR_TOP + 4, cx - 32 + i * 21 + fl * 0.5f, FLOOR_TOP + 42 + (i % 2) * 14 + fl, c);
    }
    rect(cx - 36, FLOOR_TOP, cx + 36, FLOOR_TOP + 5, Col(0.3f, 0.2f, 0.15f));
    // candles on the mantel
    for (int i = 0; i < 2; i++)
    {
        float x = cx + (i ? 50 : -50);
        rect(x - 3, 314, x + 3, 332, Col(1.0f, 0.97f, 0.88f)); glow(x, 340, 16, Col(1.0f, 0.8f, 0.4f, 0.4f)); ellipse(x, 337, 2.6f, 5.5f, Col(1.0f, 0.75f, 0.2f));
    }
    // the little magical flame that jumps out when poked
    if (g_fireJ >= 0)
    {
        float u = g_fireJ, x = cx - 20 - 90 * u, y = 240 + 120 * std::sin(u * PI);
        glow(x, y, 26, Col(1.0f, 0.6f, 0.2f, 0.5f * (1 - u)));
        ellipse(x, y, 9, 14, Col(1.0f, 0.55f, 0.15f)); ellipse(x, y - 2, 4.5f, 8, Col(1.0f, 0.92f, 0.5f));
        circle(x - 3, y + 2, 1.6f, Col(0.2f, 0.1f, 0.1f)); circle(x + 3, y + 2, 1.6f, Col(0.2f, 0.1f, 0.1f));
    }
}

static void strangeMirror(float cx, float cy)
{
    Col gold(0.92f, 0.74f, 0.30f);
    ellipse(cx, cy, 48, 70, shade(gold, 0.7f)); ellipse(cx, cy, 44, 66, gold);
    ellipse(cx, cy, 38, 60, Col(0.62f, 0.72f, 0.88f));
    ellipse(cx - 8, cy + 12, 18, 34, Col(0.78f, 0.88f, 1.0f, 0.4f));
    // reflections of the three friends - each moves on its own
    static const int who[3] = { castle_chara::C_FLICK, castle_chara::C_PIP, castle_chara::C_TOCK };
    for (int i = 0; i < 3; i++)
    {
        float rx = cx - 20 + i * 20, ry = cy - 10 + std::sin(g_t * (1.4f + i * 0.5f) + i) * 5;
        float wave = g_mirW > 0 ? std::sin(g_t * 14 + i * 2) * 14 : 0;
        castle_chara::drawPortrait(who[i], rx, ry, 10);
        if (g_mirW > 0) line(rx + 8, ry - 6, rx + 18 + wave * 0.3f, ry + 8 + wave * 0.5f, 2.4f, Col(0.55f, 0.45f, 0.4f));
    }
    ellipse(cx, cy, 38, 60, Col(0.7f, 0.8f, 1.0f, 0.18f));
}

static void staircase(float x1, float x2)
{
    Col carpet(0.70f, 0.18f, 0.28f), stoneC(0.60f, 0.56f, 0.66f);
    int n = 6;
    for (int i = 0; i < n; i++)
    {
        float y = FLOOR_TOP + i * 12, w = (x2 - x1) * (1.0f - i * 0.10f), cx = (x1 + x2) / 2;
        rect(cx - w / 2, y, cx + w / 2, y + 12, i % 2 ? shade(stoneC, 1.06f) : stoneC);
        rect(cx - w / 2 + 18, y, cx + w / 2 - 18, y + 12, i % 2 ? shade(carpet, 1.12f) : carpet);
    }
    float cx = (x1 + x2) / 2;
    for (int s = -1; s <= 1; s += 2)
    {
        float bx = cx + s * (x2 - x1) / 2;
        line(bx, FLOOR_TOP, cx + s * (x2 - x1) * 0.2f, FLOOR_TOP + 72, 4, Col(0.45f, 0.28f, 0.2f));
        circle(bx, FLOOR_TOP + 22, 4.5f, Col(0.92f, 0.74f, 0.30f));
    }
}

void drawHall(bool restored)
{
    float k = lightK();
    // wall paper
    Col w1 = mix(Col(0.30f, 0.17f, 0.42f), Col(0.46f, 0.30f, 0.56f), restored ? 0.7f : k);
    rectGrad(XL, FLOOR_TOP, XR, 620, w1, shade(w1, 0.72f));
    for (float x = XL; x < XR; x += 48) rect(x + 20, FLOOR_TOP + 60, x + 28, 590, withA(Col(1, 1, 1), 0.05f));
    for (float x = XL + 24; x < XR; x += 96)
        for (float y = 300; y < 560; y += 90) star(x, y, 5, 2, 4, 45, Col(0.95f, 0.78f, 0.32f, 0.25f));
    // wainscot
    rect(XL, FLOOR_TOP, XR, 262, Col(0.34f, 0.20f, 0.20f)); rect(XL, 258, XR, 266, Col(0.88f, 0.70f, 0.28f));
    for (float x = XL; x < XR; x += 70) { line(x, FLOOR_TOP + 6, x, 254, 2, withA(Col(0, 0, 0), 0.25f)); }
    // cornice
    rect(XL, 566, XR, 586, Col(0.92f, 0.74f, 0.30f)); rect(XL, 586, XR, 700, Col(0.20f, 0.12f, 0.28f));
    // floor
    float rows[4] = { 100, 128, 160, 200 }, tw[3] = { 100, 78, 60 };
    for (int r = 0; r < 3; r++)
        for (float x = XL + (r % 2) * tw[r] / 2; x < XR; x += tw[r])
        {
            int c = (int)std::floor((x - XL) / tw[r]) + r;
            Col col = (c & 1) ? Col(0.86f, 0.80f, 0.68f) : Col(0.28f, 0.45f, 0.50f);
            rectGrad(x, rows[r], x + tw[r], rows[r + 1], shade(col, 0.88f - 0.05f * r), col);
        }
    rect(XL, 198, XR, 204, Col(0.25f, 0.15f, 0.12f));
    // carpet
    rectGrad(300, 100, 700, 192, Col(0.62f, 0.14f, 0.24f), Col(0.78f, 0.22f, 0.32f));
    rect(300, 100, 308, 192, Col(0.95f, 0.78f, 0.32f)); rect(692, 100, 700, 192, Col(0.95f, 0.78f, 0.32f));

    staircase(330, 560);
    archDoor(131, 70, 135, 0, false, false, Col(0.50f, 0.32f, 0.22f));
    textCentered(131, 338, "<  Outside", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.7f, 0.7f));
    grandClock(232);
    // wall sconces
    for (int i = 0; i < 3; i++)
    {
        float x = 395 + i * 90 + (i == 2 ? 0 : 0) - 45 + 0;
        (void)x;
    }
    float sx[3] = { 390, 480, 580 };
    for (int i = 0; i < 3; i++)
    {
        rect(sx[i] - 3, 322, sx[i] + 3, 336, Col(0.92f, 0.74f, 0.30f));
        glow(sx[i], 346, 20, Col(1.0f, 0.82f, 0.4f, 0.35f));
        ellipse(sx[i], 343, 2.8f, 6 + std::sin(g_t * 9 + i) * 1.4f, Col(1.0f, 0.78f, 0.25f));
    }
    // the three paintings + the hidden compartment
    float px[3] = { 345, 435, 525 };
    for (int i = 0; i < 3; i++)
    {
        float cy = 405;
        if (i == 2)
        {
            float open = castle_pz::p1Open();
            // the secret compartment behind the flower portrait
            rect(px[2] - 44, cy - 56, px[2] + 44, cy + 56, Col(0.12f, 0.07f, 0.06f));
            if (open > 0.01f) { glow(px[2], cy, 70, Col(1.0f, 0.88f, 0.45f, 0.55f * open)); rect(px[2] - 40, cy - 52, px[2] + 40, cy + 52, Col(0.40f, 0.26f, 0.14f, 0.9f)); }
        }
        float shake = castle_pz::p1Shake(i);
        float rot = (i == 2) ? castle_pz::p1Rotate() : 0.0f;
        float lift = (i == 2) ? 70.0f * castle_pz::p1Open() : 0.0f;
        glPushMatrix();
        glTranslatef(px[i] + std::sin(g_t * 45) * 5 * shake * shake, cy + lift, 0);
        glRotatef(rot, 0, 0, 1);
        if (castle_pz::p1Active() && !castle_pz::p1Solved()) glow(0, 0, 70, Col(1.0f, 0.9f, 0.5f, 0.07f + 0.05f * std::sin(g_t * 3 + i)));
        bigPortraitFrame(0, 0, 66, 88, Col(0.92f, 0.74f, 0.30f));
        glPushMatrix(); glScalef(1, 1, 1); paintScene(i, 66, 88, (i == 2) ? castle_pz::p1Open() : 0.0f); glPopMatrix();
        if (shake > 0) rect(-33, -44, 33, 44, Col(0.8f, 0.1f, 0.1f, 0.25f * shake));
        glPopMatrix();
    }
    faceOval(284, 405, 22, 30, g_ladyExpr, true, 1.3f);
    riddlePortrait(635, 410);
    faceOval(715, 440, 22, 30, g_lordExpr, false, 2.1f);
    archDoor(725, 70, 128, st().hallDoorOpen ? 1.0f : 0.0f, st().hallDoorOpen, !st().hallDoorOpen, Col(0.50f, 0.32f, 0.22f));
    if (st().hallDoorOpen) textCentered(725, 332, "Passage  >", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.7f, 0.8f));
    strangeMirror(840, 440);
    fireplace(840);
    sideTable(300 + 0);
    chair(g_chairX, g_chairHop);
    chandelier(restored);
    if (restored)
        for (int i = 0; i < 3; i++) glow(px[i], 405, 70, Col(1.0f, 0.9f, 0.6f, 0.12f));
}

// ------------------------------------------------------------
// LIBRARY OF LOST MEMORIES
// ------------------------------------------------------------
static float hash01(int n) { float v = std::sin(n * 12.9898f) * 43758.5453f; return v - std::floor(v); }

static void bookRow(float x1, float x2, float y, float h, int seed, bool dimmed)
{
    float x = x1;
    int i = 0;
    while (x < x2 - 4)
    {
        float w = 7 + hash01(seed + i) * 9, hh = h * (0.72f + 0.28f * hash01(seed * 3 + i));
        if (x + w > x2) w = x2 - x;
        Col c = mix(Col(0.55f, 0.20f, 0.30f), Col(0.25f, 0.45f, 0.62f), hash01(seed + i * 7));
        if (hash01(seed + i * 11) > 0.65f) c = Col(0.78f, 0.62f, 0.25f);
        if (hash01(seed + i * 5) > 0.82f) c = Col(0.40f, 0.62f, 0.45f);
        if (dimmed) c = shade(c, 0.7f);
        rect(x, y, x + w - 1, y + hh, c);
        line(x + 1.5f, y + hh * 0.3f, x + w - 2.5f, y + hh * 0.3f, 1.2f, withA(Col(1, 0.9f, 0.5f), 0.5f));
        x += w; i++;
    }
}

static void shelfBlock(float x1, float x2, float y1, float y2, int seed)
{
    Col wood(0.34f, 0.22f, 0.20f);
    rect(x1, y1, x2, y2, Col(0.14f, 0.09f, 0.14f));
    int rows = (int)((y2 - y1) / 62);
    for (int r = 0; r < rows; r++) bookRow(x1 + 6, x2 - 6, y1 + 6 + r * 62, 50, seed + r * 31, false);
    for (int r = 0; r <= rows; r++) rect(x1, y1 + r * 62 - 3, x2, y1 + r * 62 + 4, wood);
    rect(x1 - 6, y1, x1 + 2, y2 + 4, shade(wood, 0.85f)); rect(x2 - 2, y1, x2 + 6, y2 + 4, shade(wood, 0.85f));
}

float libBookX(int i)
{
    static const float bx[9] = { 330, 680, 500, 415, 590, 250, 760, 440, 600 };
    if (i == 4) return g_fx;
    return bx[i] + std::sin(g_t * 0.7f + i) * 14;
}
float libBookY(int i)
{
    static const float by[9] = { 420, 430, 490, 345, 360, 330, 335, 530, 300 };
    if (i == 4) return g_fy;
    return by[i] + std::sin(g_t * 1.1f + i * 1.7f) * 10;
}

static void floatBook(float x, float y, float rot, const Col& c, float open, float aura)
{
    if (aura > 0) glow(x, y, 46, withA(c, 0.5f * aura));
    glPushMatrix(); glTranslatef(x, y, 0); glRotatef(rot, 0, 0, 1);
    paperShadow(2, -2, 0.2f);
    if (open > 0.05f)
    {
        float fl = std::sin(g_t * 8 + x) * 5 * open;
        float l[8] = { 0, -14, -26, -10 + fl, -26, 14 + fl * 0.5f, 0, 14 }, r2[8] = { 0, -14, 26, -10 - fl, 26, 14 - fl * 0.5f, 0, 14 };
        poly(l, 4, Col(1.0f, 0.96f, 0.82f)); poly(r2, 4, Col(0.98f, 0.92f, 0.76f));
        line(0, -14, 0, 14, 2, shade(c, 0.7f));
        for (int i = 0; i < 3; i++) { line(-20, -4 + i * 5, -6, -4 + i * 5, 1, Col(0.5f, 0.4f, 0.3f, 0.6f)); line(6, -4 + i * 5, 20, -4 + i * 5, 1, Col(0.5f, 0.4f, 0.3f, 0.6f)); }
    }
    else
    {
        roundRect(-15, -19, 15, 19, 2, c); rect(-15, -19, -11, 19, shade(c, 0.7f));
        rect(-9, 9, 11, 14, Col(1.0f, 0.9f, 0.55f)); star(2, -4, 5, 2.2f, 5, 0, Col(1.0f, 0.88f, 0.4f, 0.9f));
    }
    noShadow();
    glPopMatrix();
}

static void spiralStairs(float cx, bool open, float spin)
{
    Col wood(0.52f, 0.34f, 0.24f);
    rect(cx - 5, FLOOR_TOP, cx + 5, 520, shade(wood, 0.7f));
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < 14; i++)
        {
            float a = i * 0.95f + spin;
            bool front = std::sin(a) > 0;
            if ((pass == 0) == front) continue;
            float x = cx + std::cos(a) * 52, y = FLOOR_TOP + 6 + i * 22;
            ellipse(x, y, 30, 7, shade(wood, front ? 1.15f : 0.8f));
            ellipse(x, y - 3, 30, 5, shade(wood, front ? 1.3f : 0.9f));
        }
    if (open) { glow(cx, 505, 60, Col(1.0f, 0.88f, 0.5f, 0.5f + 0.15f * std::sin(g_t * 3))); textCentered(cx, 535, "Up  >", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.7f)); }
}

static void miniRoom(float cx, float cy, float s)
{
    glPushMatrix(); glTranslatef(cx, cy, 0); glScalef(s, s, 1);
    paperShadow(3, -3, 0.3f);
    roundRect(-78, -52, 78, 52, 8, Col(0.99f, 0.93f, 0.76f));
    noShadow();
    rect(-70, -44, 70, 44, Col(0.62f, 0.40f, 0.42f));
    rect(-70, -44, 70, -24, Col(0.45f, 0.30f, 0.25f));
    rect(-66, -30, -20, -8, Col(0.85f, 0.35f, 0.40f)); rect(-66, -30, -62, -12, Col(0.4f, 0.25f, 0.2f));          // tiny bed
    rect(8, -30, 40, -26, Col(0.5f, 0.32f, 0.22f)); rect(12, -44, 15, -30, Col(0.5f, 0.32f, 0.22f)); rect(33, -44, 36, -30, Col(0.5f, 0.32f, 0.22f));   // tiny table
    rect(16, -26, 24, -17, Col(0.95f, 0.95f, 0.98f));                                                              // cup
    line(20, -14, 18, -6, 1.4f, Col(1, 1, 1, 0.6f)); line(23, -14, 25, -4, 1.4f, Col(1, 1, 1, 0.6f));
    rect(46, -44, 62, -34, Col(0.6f, 0.4f, 0.25f)); rect(48, -34, 60, -22, Col(0.85f, 0.2f, 0.3f));              // tiny chair
    glow(-30, 26, 24, Col(1.0f, 0.9f, 0.5f, 0.5f)); circle(-30, 26, 6, Col(1.0f, 0.9f, 0.5f));                    // lamp
    rect(30, 20, 56, 38, Col(0.55f, 0.75f, 0.95f)); line(43, 20, 43, 38, 1.2f, Col(1, 1, 1));                    // window
    textCentered(0, -58, "a tiny room!", GLUT_BITMAP_HELVETICA_12, Col(0.5f, 0.3f, 0.15f));
    glPopMatrix();
}

void drawLibrary(bool restored)
{
    float k = lightK();
    // back wall + window
    Col w1 = mix(Col(0.16f, 0.14f, 0.36f), Col(0.28f, 0.26f, 0.52f), restored ? 0.7f : k);
    rectGrad(XL, FLOOR_TOP, XR, 640, w1, shade(w1, 0.7f));
    brickWall(XL, FLOOR_TOP, XR, 600, w1, 40, 80);
    float wx = 500, wy = 400;
    rect(wx - 100, wy - 100, wx + 100, wy + 100, shade(Col(0.40f, 0.28f, 0.24f), 0.8f)); dome(wx, wy + 100, 100, 70, shade(Col(0.40f, 0.28f, 0.24f), 0.8f));
    rect(wx - 90, wy - 92, wx + 90, wy + 100, Col(0.08f, 0.10f, 0.28f)); dome(wx, wy + 100, 90, 62, Col(0.08f, 0.10f, 0.28f));
    circle(wx + 30, wy + 60, 22, Col(1.0f, 0.97f, 0.82f)); glow(wx + 30, wy + 60, 60, Col(1.0f, 0.95f, 0.7f, 0.3f));
    for (int i = 0; i < 12; i++) circle(wx - 80 + hash01(i) * 160, wy - 70 + hash01(i + 9) * 170, 1.5f, Col(1, 1, 0.9f, 0.5f + 0.5f * std::sin(g_t * 2 + i)));
    line(wx, wy - 92, wx, wy + 150, 4, Col(0.40f, 0.28f, 0.24f)); line(wx - 90, wy + 20, wx + 90, wy + 20, 4, Col(0.40f, 0.28f, 0.24f));
    // shelves
    shelfBlock(62, 265, FLOOR_TOP, 560, 3);
    shelfBlock(735, 938, FLOOR_TOP, 560, 11);
    shelfBlock(275, 725, FLOOR_TOP, FLOOR_TOP + 78, 21);
    // the sliding shelf and what it hides
    float sl = g_shelf;
    rect(560, FLOOR_TOP + 4, 700, FLOOR_TOP + 76, Col(0.07f, 0.05f, 0.10f));
    glow(630, FLOOR_TOP + 38, 40, Col(1.0f, 0.88f, 0.5f, 0.35f * sl));
    rect(628, FLOOR_TOP + 4, 633, FLOOR_TOP + 22, Col(0.9f, 0.75f, 0.3f)); circle(630.5f, FLOOR_TOP + 28, 5, Col(1.0f, 0.9f, 0.5f));
    glPushMatrix(); glTranslatef(-95 * sl, 0, 0);
    rect(560, FLOOR_TOP + 2, 700, FLOOR_TOP + 78, Col(0.14f, 0.09f, 0.14f)); bookRow(566, 694, FLOOR_TOP + 8, 50, 77, false);
    rect(560, FLOOR_TOP + 72, 700, FLOOR_TOP + 80, Col(0.34f, 0.22f, 0.20f));
    glPopMatrix();
    // floor
    for (int r = 0; r < 4; r++)
        for (float x = XL + (r % 2) * 50; x < XR; x += 100)
            rectGrad(x, 100 + r * 26, x + 98, 100 + r * 26 + 25, Col(0.22f, 0.14f, 0.14f), Col(0.30f, 0.19f, 0.17f));
    rect(XL, 198, XR, 204, Col(0.18f, 0.11f, 0.11f));
    // rug under the table
    ellipse(500, 140, 170, 36, Col(0.35f, 0.18f, 0.45f)); ellipse(500, 140, 150, 30, Col(0.50f, 0.28f, 0.60f)); ellipse(500, 140, 110, 21, Col(0.35f, 0.18f, 0.45f));
    // mouse hole and the dusty book
    dome(190, FLOOR_TOP + 2, 17, 26, Col(0.04f, 0.02f, 0.06f)); rect(173, FLOOR_TOP + 1, 207, FLOOR_TOP + 4, Col(0.5f, 0.35f, 0.25f));
    circle(188, FLOOR_TOP + 10, 1.8f, Col(1, 0.9f, 0.4f)); circle(194, FLOOR_TOP + 10, 1.8f, Col(1, 0.9f, 0.4f));
    float dj = std::sin(clamp01(g_dusty) * PI) * 14;
    glPushMatrix(); glTranslatef(790, 392 + dj, 0); glRotatef(g_dusty > 0 ? std::sin(g_t * 30) * 8 : 0, 0, 0, 1);
    rect(-9, -22, 9, 24, Col(0.55f, 0.50f, 0.42f)); rect(-9, 8, 9, 13, Col(0.6f, 0.58f, 0.5f));
    for (int i = 0; i < 4; i++) circle(-6 + i * 4, 26 + (i % 2) * 4, 2.5f, Col(0.8f, 0.78f, 0.74f, 0.7f));
    glPopMatrix();
    // reading table
    Col wood(0.42f, 0.27f, 0.22f);
    rect(480, 124, 520, 200, shade(wood, 0.8f)); ellipse(500, 124, 56, 10, shade(wood, 0.7f));
    ellipse(500, 202, 104, 24, shade(wood, 0.85f)); ellipse(500, 206, 104, 22, wood);
    float tg = castle_pz::p2BookGlow();
    glow(500, 228, 100 + 40 * tg, Col(1.0f, 0.88f, 0.5f, 0.25f + 0.25f * tg));
    if (tg > 0.5f)
    {
        roundRect(470, 212, 530, 244, 3, Col(0.62f, 0.25f, 0.55f)); rect(470, 212, 478, 244, Col(0.45f, 0.15f, 0.40f)); star(502, 229, 9, 4, 5, g_t * 30, Col(1.0f, 0.88f, 0.4f));
    }
    else
    {
        float l[8] = { 500, 212, 448, 218, 444, 242, 500, 236 }, r2[8] = { 500, 212, 552, 218, 556, 242, 500, 236 };
        poly(l, 4, Col(1.0f, 0.96f, 0.82f)); poly(r2, 4, Col(0.98f, 0.92f, 0.76f));
        for (int i = 0; i < 3; i++) { float ph = std::fmod(g_t * 0.7f + i * 0.33f, 1.0f); float cx2 = 470 + i * 30; star(cx2, 244 + ph * 50, 4, 1.8f, 5, g_t * 60, Col(1.0f, 0.88f, 0.4f, 1.0f - ph)); }
    }
    spiralStairs(850, st().libStairOpen, 0.0f);
    archDoor(112, 62, 118, 0, false, false, Col(0.50f, 0.32f, 0.22f));
    textCentered(112, 326, "<  Hall", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.7f, 0.7f));
    // floating books: three clue books glow until they have been read
    static const Col cc[3] = { Col(0.95f, 0.75f, 0.25f), Col(0.65f, 0.40f, 0.92f), Col(0.30f, 0.78f, 0.90f) };
    for (int i = 0; i < 9; i++)
    {
        float x = libBookX(i), y = libBookY(i);
        if (restored) { x = 330 + i * 40; y = FLOOR_TOP + 90; if (i == 4) continue; floatBook(x, y, 0, i < 3 ? cc[i] : Col(0.5f, 0.3f, 0.5f), 0, 0); continue; }
        if (i < 3) floatBook(x, y, std::sin(g_t + i) * 10, cc[i], g_clueOpen[i] > 0 ? 1.0f : 0.0f, castle_pz::p2ClueFound(i) ? 0.25f : 0.8f + 0.2f * std::sin(g_t * 3 + i));
        else if (i == 3) floatBook(x, y, std::sin(g_t * 2) * 8, Col(0.80f, 0.35f, 0.35f), std::fmod(g_t * (g_chatty > 0 ? 4.0f : 1.3f), 1.0f) < 0.5f ? 1.0f : 0.0f, g_chatty > 0 ? 0.6f : 0.1f);
        else if (i == 4) floatBook(x, y, std::sin(g_t * 3) * 12, Col(0.35f, 0.62f, 0.45f), std::sin(g_t * 6) > 0 ? 1.0f : 0.0f, g_follow >= 0 ? 0.4f : 0.15f);
        else floatBook(x, y, std::sin(g_t * 0.8f + i) * 14, mix(Col(0.55f, 0.25f, 0.35f), Col(0.25f, 0.45f, 0.62f), hash01(i)), std::sin(g_t * 5 + i) > 0.6f ? 1.0f : 0.0f, 0);
    }
    // a floating book bonks Flick on the head
    if (g_bonk >= 0)
    {
        float u = g_bonk / 1.3f, bx = g_bonkX + (1 - clamp01(u * 2.0f)) * 90, by = g_bonkY + 80 * (1 - clamp01(u * 2.0f)) + std::sin(clamp01(u * 2.0f) * PI) * 20;
        floatBook(bx, by, u * 360 * (1 - clamp01(u * 2)), Col(0.80f, 0.35f, 0.35f), 0, 0.5f);
        if (u > 0.5f && u < 0.7f) star(g_bonkX, g_bonkY + 8, 10, 4, 6, g_t * 200, Col(1, 0.9f, 0.3f));
    }
    if (g_mouse > 0) { float a = clamp01(std::min(g_mouse * 6.0f, 1.0f)); miniRoom(215, 320, easeOutBack(a)); }
    if (restored) glow(500, 300, 260, Col(1.0f, 0.9f, 0.6f, 0.10f));
}

// the memory: the dragon standing guard beside the castle
void drawMemory(float a)
{
    if (a <= 0.01f) return;
    overlay(Col(0.14f, 0.09f, 0.05f, 0.80f * a));
    float cx = 500, cy = 340;
    glow(cx, cy, 360, Col(1.0f, 0.85f, 0.5f, 0.28f * a));
    glPushMatrix(); glTranslatef(cx, cy, 0);
    // sepia frame
    roundRect(-300, -170, 300, 170, 10, Col(0.88f, 0.72f, 0.45f, a));
    rectGrad(-290, -160, 290, 160, Col(0.30f, 0.20f, 0.14f, a), Col(0.70f, 0.50f, 0.30f, a));
    for (int i = 0; i < 26; i++) circle(-270 + hash01(i) * 540, -20 + hash01(i + 5) * 170, 1.5f, Col(1, 0.95f, 0.75f, a * (0.4f + 0.6f * std::sin(g_t * 2 + i))));
    // castle silhouette
    Col sil(0.16f, 0.10f, 0.08f, a);
    rect(-200, -160, -40, -40, sil); rect(-190, -40, -150, 20, sil); rect(-90, -40, -50, 10, sil); rect(-150, -40, -90, 50, sil);
    tri(-198, 20, -142, 20, -170, 70, sil); tri(-100, 10, -40, 10, -70, 56, sil); tri(-160, 50, -80, 50, -120, 100, sil);
    for (int i = 0; i < 5; i++) rect(-185 + i * 28, -110 + (i % 2) * 30, -175 + i * 28, -90 + (i % 2) * 30, Col(1.0f, 0.88f, 0.5f, a));
    // protective golden dome
    float pulse = 1.0f + 0.03f * std::sin(g_t * 2);
    glPushMatrix(); glTranslatef(-120, -90, 0); glScalef(pulse, pulse, 1);
    ring(0, 0, 148, 154, Col(1.0f, 0.88f, 0.45f, 0.5f * a)); circle(0, 0, 150, Col(1.0f, 0.88f, 0.45f, 0.10f * a));
    glPopMatrix();
    // the dragon, wings wide, standing beside the walls
    glPushMatrix(); glTranslatef(135, -70, 0); glScalef(1.7f, 1.7f, 1);
    Col d(0.30f, 0.60f, 0.52f, a), wg(0.80f, 0.50f, 0.65f, a);
    float fl = std::sin(g_t * 2.4f) * 6;
    float w1[] = { -10, 18, -52, 70 + fl, -34, 100 + fl, -8, 82 + fl, 10, 112 + fl, 24, 70, 36, 30 };
    poly(w1, 7, wg);
    ellipse(0, 0, 38, 24, d); ellipse(2, -8, 30, 12, Col(0.95f, 0.82f, 0.5f, a));
    circle(42, 20, 14, d); ellipse(56, 14, 11, 8, d); circle(46, 24, 4, Col(1, 1, 1, a)); circle(47, 24, 2, Col(0.1f, 0.1f, 0.2f, a));
    ellipse(-14, -22, 7, 11, d); ellipse(16, -22, 7, 11, d);
    float tp[8] = { -34, -2, -62, -12 + fl, -84, -4, -100, 12 + fl }; ribbonTaper(tp, 4, 16, 3, d);
    glPopMatrix();
    textCentered(0, -150, "A memory of long ago...", GLUT_BITMAP_HELVETICA_18, Col(1.0f, 0.95f, 0.8f, a));
    glPopMatrix();
}

// ------------------------------------------------------------
// UPSIDE-DOWN TOWER
// ------------------------------------------------------------
static void gear(float x, float y, float r, int teeth, float angDeg, const Col& c, float scale)
{
    glPushMatrix(); glTranslatef(x, y, 0); glRotatef(angDeg, 0, 0, 1); glScalef(scale, scale, 1);
    for (int i = 0; i < teeth; i++)
    {
        float a = i * 2 * PI / teeth, w = PI / teeth * 0.55f;
        float ca = std::cos(a), sa = std::sin(a), cl = std::cos(a - w), sl = std::sin(a - w), cr = std::cos(a + w), sr = std::sin(a + w);
        tri(cl * (r - 2), sl * (r - 2), cr * (r - 2), sr * (r - 2), ca * (r + 8), sa * (r + 8), shade(c, 0.9f));
    }
    circle(0, 0, r, c);
    ring(0, 0, r * 0.55f, r * 0.62f, shade(c, 0.7f));
    for (int i = 0; i < 4; i++) { float a = i * 1.5708f; line(0, 0, std::cos(a) * r * 0.58f, std::sin(a) * r * 0.58f, 4, shade(c, 0.75f)); }
    circle(0, 0, r * 0.18f, shade(c, 1.2f));
    glPopMatrix();
}

static void mirrorPlate(int i)
{
    float x = MIRROR_X[i], y = MIRROR_Y[i];
    static const float ang[4] = { 45, 0, 135, 90 };
    int stt = castle_pz::p3MirrorState(i);
    circle(x, y, 30, Col(0.30f, 0.26f, 0.40f)); ring(x, y, 26, 31, Col(0.85f, 0.68f, 0.28f));
    glPushMatrix(); glTranslatef(x, y, 0); glRotatef(ang[stt], 0, 0, 1);
    roundRect(-26, -4.5f, 26, 4.5f, 2, Col(0.78f, 0.90f, 1.0f));
    rect(-22, 0.5f, 16, 2.5f, Col(1, 1, 1, 0.8f));
    glPopMatrix();
    float w = castle_pz::p3MirrorWave(i);
    if (w > 0)                                                        // the reflection waves on its own
    {
        float hy = y + 44 + std::sin(g_t * 10) * 2;
        castle_chara::drawPortrait(i == 0 ? castle_chara::C_FLICK : castle_chara::C_PIP, x + 40, hy, 13);
        line(x + 53, hy - 6, x + 66, hy + 6 + std::sin(g_t * 16) * 8, 3, Col(0.55f, 0.42f, 0.35f));
    }
}

static void floatingFurniture(float t)
{
    float fb = g_furn;
    // chair
    glPushMatrix(); glTranslatef(480 + std::sin(t * 0.6f) * 16, 395 + std::sin(t * 0.9f) * 12 + fb * 20, 0); glRotatef(std::sin(t * 0.5f) * 25 + fb * 90, 0, 0, 1); glScalef(0.55f, 0.55f, 1);
    glTranslatef(0, -(ROOM_HERO_Y + 20), 0); chair(0, 0); glPopMatrix();
    // little table
    glPushMatrix(); glTranslatef(410 + std::cos(t * 0.5f) * 12, 345 + std::sin(t * 0.8f + 1) * 10, 0); glRotatef(std::cos(t * 0.4f) * 30, 0, 0, 1);
    ellipse(0, 0, 24, 6, Col(0.55f, 0.36f, 0.26f)); rect(-3, -22, 3, 0, Col(0.45f, 0.30f, 0.22f)); glPopMatrix();
    // teacup with a swirl of steam
    glPushMatrix(); glTranslatef(555 + std::sin(t * 0.7f) * 10, 360 + std::sin(t * 1.1f) * 8, 0); glRotatef(std::sin(t * 0.9f) * 40, 0, 0, 1);
    rect(-8, -8, 8, 6, Col(0.97f, 0.97f, 1.0f)); ring(10, 0, 3, 5, Col(0.97f, 0.97f, 1.0f)); glPopMatrix();
}

void drawTower()
{
    float k = lightK();
    float tilt = castle_pz::p3Tilt();
    // ---- background (tilts while the mechanism is out of position) ----
    glPushMatrix(); glTranslatef(500, 343, 0); glRotatef(tilt, 0, 0, 1); glTranslatef(-500, -343, 0);
    Col w1 = mix(Col(0.17f, 0.22f, 0.36f), Col(0.28f, 0.34f, 0.50f), k);
    rectGrad(XL - 200, FLOOR_TOP - 200, XR + 200, 800, w1, shade(w1, 0.7f));
    brickWall(XL - 200, FLOOR_TOP - 150, XR + 200, 760, w1, 34, 70);
    for (int i = 0; i < 40; i++) circle(XL + hash01(i) * 1600, 480 + hash01(i + 7) * 260, 1.6f, Col(1, 1, 0.85f, 0.35f + 0.4f * std::sin(g_t * 2 + i)));
    // ceiling vault ribs
    for (int i = -6; i <= 6; i++) line(500 + i * 20, 760, 500 + i * 110, 566, 5, shade(w1, 1.2f));
    ring(500, 690, 0, 0, Col(0, 0, 0, 0));
    // great background gears
    float sp = castle_pz::p3Gears();
    gear(500, 440, 150, 22, g_t * (6 + 20 * sp), withA(shade(w1, 1.35f), 0.35f), 1.0f);
    gear(250, 540, 80, 14, -g_t * (10 + 30 * sp), withA(shade(w1, 1.3f), 0.35f), 1.0f);
    gear(850, 470, 90, 16, g_t * 9, withA(shade(w1, 1.3f), 0.35f), 1.0f);
    // floor with a glowing rune circle
    rectGrad(XL - 200, -100, XR + 200, 204, Col(0.20f, 0.20f, 0.30f), Col(0.34f, 0.33f, 0.46f));
    for (int r = 0; r < 4; r++) for (float x = XL + (r % 2) * 45; x < XR; x += 90) line(x, 100 + r * 26, x + 90, 100 + r * 26, 1.3f, Col(0, 0, 0, 0.25f));
    rect(XL - 200, 198, XR + 200, 206, Col(0.15f, 0.14f, 0.24f));
    float mg = castle_pz::p3MechGlow();
    ellipse(480, 146, 160, 34, Col(0.55f, 0.40f, 0.85f, 0.15f + 0.25f * mg));
    for (int i = 0; i < 8; i++) { float a = i * 0.785f + g_t * 0.4f; star(480 + std::cos(a) * 120, 146 + std::sin(a) * 25, 5, 2, 4, a * 57, Col(0.9f, 0.8f, 1.0f, 0.4f + 0.3f * mg)); }
    glPopMatrix();

    // ---- fixed mechanism ----
    archDoor(100, 62, 118, 0, false, false, Col(0.45f, 0.40f, 0.52f));
    textCentered(100, 326, "<  Library", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.7f, 0.7f));
    spiralStairs(912, false, g_t * 0.6f);                                  // stairs that keep rotating
    floatingFurniture(g_t);

    // hidden door behind the pendulum
    float door = castle_pz::p3Door();
    rect(745, FLOOR_TOP, 835, 330, Col(0.30f, 0.30f, 0.42f)); dome(790, 330, 45, 40, Col(0.30f, 0.30f, 0.42f));
    brickWall(745, FLOOR_TOP, 835, 330, Col(0.30f, 0.30f, 0.42f), 22, 30);
    if (door > 0.01f)
    {
        glow(790, 270, 90, Col(1.0f, 0.88f, 0.5f, 0.5f * door));
        rect(755, FLOOR_TOP, 825, 330, Col(1.0f, 0.9f, 0.55f, door)); dome(790, 330, 35, 32, Col(1.0f, 0.9f, 0.55f, door));
        glPushMatrix(); glTranslatef(755, 0, 0); glScalef(1.0f - 0.8f * door, 1, 1);
        rect(0, FLOOR_TOP, 70, 330, Col(0.40f, 0.30f, 0.30f)); dome(35, 330, 35, 32, Col(0.40f, 0.30f, 0.30f)); glPopMatrix();
        if (door > 0.9f) textCentered(790, 372, "Hidden door  >", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.7f));
    }
    else star(790, 262, 12, 5, 6, g_t * 8, Col(0.65f, 0.55f, 0.95f, 0.35f));

    // gears
    static const Col gc[3] = { Col(0.78f, 0.55f, 0.28f), Col(0.55f, 0.65f, 0.72f), Col(0.78f, 0.55f, 0.28f) };
    static const int teeth[3] = { 11, 9, 12 };
    int step = castle_pz::p3Step();
    for (int i = 0; i < 3; i++)
    {
        bool ok = castle_pz::p3GearAligned(i);
        float kick = 1.0f + 0.10f * castle_pz::p3GearKick(i);
        float gx = GEAR_X[i], gy = GEAR_Y[i], gr = GEAR_R[i];
        if (ok) glow(gx, gy, gr * 2.2f, Col(1.0f, 0.88f, 0.45f, 0.4f));
        Col c = ok ? mix(gc[i], Col(1.0f, 0.88f, 0.45f), 0.5f) : gc[i];
        gear(gx, gy, gr, teeth[i], castle_pz::p3GearAngle(i) * (i == 1 ? -1.0f : 1.0f), c, kick);
        // the golden target mark and the notch that must reach it
        float ta = (90.0f + castle_pz::p3GearTarget(i) * (i == 1 ? -1.0f : 1.0f)) * 0.017453f;
        tri(gx + std::cos(ta) * (gr + 18) - 5, gy + std::sin(ta) * (gr + 18) + 5, gx + std::cos(ta) * (gr + 18) + 5, gy + std::sin(ta) * (gr + 18) + 5, gx + std::cos(ta) * (gr + 11), gy + std::sin(ta) * (gr + 11), Col(1.0f, 0.82f, 0.25f));
        float na = (90.0f + castle_pz::p3GearAngle(i) * (i == 1 ? -1.0f : 1.0f)) * 0.017453f;
        circle(gx + std::cos(na) * (gr - 8), gy + std::sin(na) * (gr - 8), 5, Col(0.82f, 0.18f, 0.28f));
        if (step == castle_pz::P3_GEARS && !ok) ring(gx, gy, gr + 22, gr + 24, Col(1.0f, 0.9f, 0.5f, 0.25f + 0.2f * std::sin(g_t * 4 + i)));
    }
    // the lantern and its beam
    bool beamOn = castle_pz::p3BeamOn();
    roundRect(LANTERN_X - 24, LANTERN_Y - 30, LANTERN_X + 24, LANTERN_Y + 30, 6, Col(0.62f, 0.46f, 0.24f));
    rect(LANTERN_X - 16, LANTERN_Y - 22, LANTERN_X + 16, LANTERN_Y + 22, beamOn ? Col(1.0f, 0.95f, 0.65f) : Col(0.18f, 0.14f, 0.12f));
    for (int i = -1; i <= 1; i++) line(LANTERN_X - 16, LANTERN_Y + i * 12, LANTERN_X + 16, LANTERN_Y + i * 12, 2, Col(0.62f, 0.46f, 0.24f));
    if (beamOn)
    {
        glow(LANTERN_X, LANTERN_Y, 70, Col(1.0f, 0.92f, 0.5f, 0.5f));
        float xy[16]; int n = castle_pz::p3Beam(xy);
        bool hit = castle_pz::p3BeamHitsMech();
        ribbon(xy, n, 14, Col(1.0f, 0.92f, 0.5f, 0.20f)); ribbon(xy, n, 6, Col(1.0f, 0.97f, 0.75f, hit ? 0.95f : 0.7f));
        glow(xy[(n - 1) * 2], xy[(n - 1) * 2 + 1], 26, Col(1.0f, 0.95f, 0.6f, 0.6f));
    }
    for (int i = 0; i < 2; i++) mirrorPlate(i);
    if (step == castle_pz::P3_MIRRORS) for (int i = 0; i < 2; i++) ring(MIRROR_X[i], MIRROR_Y[i], 36, 38, Col(1.0f, 0.9f, 0.5f, 0.25f + 0.2f * std::sin(g_t * 4)));
    // central mechanism
    {
        float mgl = castle_pz::p3MechGlow();
        float rot = g_t * (10 + 70 * mgl);
        glow(MECH_X, MECH_Y, 100, Col(1.0f, 0.88f, 0.5f, 0.15f + 0.45f * mgl));
        circle(MECH_X, MECH_Y, 56, Col(0.30f, 0.24f, 0.38f)); ring(MECH_X, MECH_Y, 50, 58, Col(0.88f, 0.70f, 0.28f));
        glPushMatrix(); glTranslatef(MECH_X, MECH_Y, 0); glRotatef(rot, 0, 0, 1);
        for (int i = 0; i < 8; i++) { float a = i * 0.785f; line(std::cos(a) * 20, std::sin(a) * 20, std::cos(a) * 48, std::sin(a) * 48, 4, Col(0.88f, 0.70f, 0.28f)); circle(std::cos(a) * 48, std::sin(a) * 48, 5, Col(0.95f, 0.78f, 0.32f)); }
        glPopMatrix();
        circle(MECH_X, MECH_Y, 24, mix(Col(0.25f, 0.18f, 0.40f), Col(1.0f, 0.9f, 0.5f), mgl));
        circle(MECH_X - 6, MECH_Y + 7, 7, Col(1, 1, 1, 0.5f));
        if (step == castle_pz::P3_MECH) ring(MECH_X, MECH_Y, 64, 68, Col(1.0f, 0.9f, 0.5f, 0.35f + 0.3f * std::sin(g_t * 5)));
    }
    // pendulum with its green zone
    {
        float th = castle_pz::p3PendulumAngle();
        float zone = castle_pz::p3ZoneAngle(), half = castle_pz::p3ZoneHalf();
        bool active = step == castle_pz::P3_PENDULUM;
        float zp[40]; int zn = 0;
        for (float a = zone - half; a <= zone + half + 0.1f; a += half / 3)
        { float r2 = a * 0.017453f; zp[zn * 2] = PEND_X + std::sin(r2) * PEND_LEN; zp[zn * 2 + 1] = PEND_Y - std::cos(r2) * PEND_LEN; zn++; }
        ribbon(zp, zn, 12, Col(0.25f, 0.85f, 0.45f, active ? 0.8f : 0.3f));
        if (active) glow(zp[(zn / 2) * 2], zp[(zn / 2) * 2 + 1], 36, Col(0.3f, 1.0f, 0.5f, 0.35f));
        float r = th * 0.017453f;
        float bx = PEND_X + std::sin(r) * PEND_LEN, by = PEND_Y - std::cos(r) * PEND_LEN;
        circle(PEND_X, PEND_Y, 8, Col(0.88f, 0.70f, 0.28f));
        line(PEND_X, PEND_Y, bx, by, 4, Col(0.78f, 0.62f, 0.28f));
        glow(bx, by, 40, Col(1.0f, 0.85f, 0.4f, castle_pz::p3PendulumLocked() ? 0.6f : 0.25f));
        circle(bx, by, 24, Col(0.92f, 0.74f, 0.30f)); circle(bx, by, 15, Col(1.0f, 0.88f, 0.5f)); circle(bx - 5, by + 6, 5, Col(1, 1, 1, 0.5f));
    }
}

// ------------------------------------------------------------
// hit tests, labels, pokes
// ------------------------------------------------------------
void symbolPos(int i, float& x, float& y) { static const float xs[3] = { 370, 500, 630 }; x = xs[i]; y = 238; }
void pagePos(float& x, float& y) { x = 500; y = 400; }

static float segDist(float px, float py, float ax, float ay, float bx, float by)
{
    float dx = bx - ax, dy = by - ay, t = clamp01(((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy));
    return std::hypot(px - (ax + t * dx), py - (ay + t * dy));
}

int hit(int room, float x, float y)
{
    if (room == RM_HALL)
    {
        if (inEllipse(x, y, 840, 440, 48, 70)) return O_H_MIRROR;
        if (inRect(x, y, 778, FLOOR_TOP, 902, 312)) return O_H_FIRE;
        if (inRect(x, y, 635 - 46, 410 - 60, 635 + 46, 410 + 60)) return O_H_RIDDLE;
        if (inEllipse(x, y, 715, 440, 26, 36)) return O_H_LORD;
        if (inEllipse(x, y, 284, 405, 26, 36)) return O_H_LADY;
        static const float px[3] = { 345, 435, 525 };
        for (int i = 0; i < 3; i++)
        {
            float lift = i == 2 ? 70.0f * castle_pz::p1Open() : 0.0f;
            if (inRect(x, y, px[i] - 40, 405 + lift - 50, px[i] + 40, 405 + lift + 50)) return O_H_BIRD + i;
        }
        if (inRect(x, y, 198, FLOOR_TOP, 266, 424)) return O_H_CLOCK;
        if (inRect(x, y, g_chairX - 30, 118, g_chairX + 28, 230)) return O_H_CHAIR;
        if (inRect(x, y, 94, FLOOR_TOP, 168, 336)) return O_H_DOOR_BACK;
        if (inRect(x, y, 688, FLOOR_TOP, 762, 332)) return O_H_DOOR_FWD;
        if (inRect(x, y, 405, 488, 535, 572)) return O_H_CHANDELIER;
    }
    else if (room == RM_LIBRARY)
    {
        for (int i = 0; i < 5; i++) if (std::hypot(x - libBookX(i), y - libBookY(i)) < 28) return i < 3 ? O_L_CLUE0 + i : (i == 3 ? O_L_CHATTY : O_L_FOLLOW);
        if (inRect(x, y, 776, 366, 806, 424)) return O_L_DUSTY;
        if (inEllipse(x, y, 190, 218, 26, 30)) return O_L_MOUSE;
        if (inRect(x, y, 545, FLOOR_TOP, 705, FLOOR_TOP + 80)) return O_L_SHELF;
        if (inEllipse(x, y, 500, 215, 112, 40)) return O_L_TABLE;
        if (inRect(x, y, 795, FLOOR_TOP, 906, 540)) return O_L_STAIRS;
        if (inRect(x, y, 80, FLOOR_TOP, 146, 324)) return O_L_DOOR_BACK;
    }
    else if (room == RM_TOWER)
    {
        for (int i = 0; i < 3; i++) if (std::hypot(x - GEAR_X[i], y - GEAR_Y[i]) < GEAR_R[i] + 6) return O_T_GEAR0 + i;
        for (int i = 0; i < 2; i++) if (std::hypot(x - MIRROR_X[i], y - MIRROR_Y[i]) < 32) return O_T_MIRROR0 + i;
        float r = castle_pz::p3PendulumAngle() * 0.017453f, bx = PEND_X + std::sin(r) * PEND_LEN, by = PEND_Y - std::cos(r) * PEND_LEN;
        if (std::hypot(x - bx, y - by) < 34 || segDist(x, y, PEND_X, PEND_Y, bx, by) < 12) return O_T_PENDULUM;
        if (std::hypot(x - MECH_X, y - MECH_Y) < 60) return O_T_MECH;
        if (inRect(x, y, 70, FLOOR_TOP, 132, 324)) return O_T_DOOR_BACK;
        if (st().towerOpen && inRect(x, y, 745, FLOOR_TOP, 835, 340)) return O_T_DOOR_FWD;
        if (std::hypot(x - 480, y - 395) < 40 || std::hypot(x - 410, y - 345) < 30 || std::hypot(x - 555, y - 360) < 24) return O_T_FURNITURE;
    }
    else if (room == RM_TERRACE)
    {
        for (int i = 0; i < 3; i++) { float sx, sy; symbolPos(i, sx, sy); if (castle_pz::symVisible() > 0.5f && std::hypot(x - sx, y - sy) < 42) return O_F_SYM0 + i; }
    }
    return O_NONE;
}

const char* label(int obj)
{
    switch (obj)
    {
    case O_H_BIRD: return "Portrait: a bird on a branch";
    case O_H_MOON: return "Portrait: the moon over a lake";
    case O_H_FLOWER: return "Portrait: a flower in the sunlight";
    case O_H_RIDDLE: return "Talking portrait";
    case O_H_LORD: return "Portrait of a lord";
    case O_H_LADY: return "Portrait of a lady";
    case O_H_CHAIR: return "Chair";
    case O_H_FIRE: return "Magical fireplace";
    case O_H_MIRROR: return "Strange mirror";
    case O_H_CLOCK: return "Giant clock";
    case O_H_CHANDELIER: return "Floating chandelier";
    case O_H_DOOR_BACK: return "Back to the castle entrance";
    case O_H_DOOR_FWD: return st().hallDoorOpen ? "Hidden passage to the library" : "Locked door";
    case O_L_CLUE0: case O_L_CLUE1: case O_L_CLUE2: return castle_pz::p2ClueFound(obj - O_L_CLUE0) ? "Floating book (read)" : "Glowing floating book";
    case O_L_CHATTY: return "Chatty book";
    case O_L_FOLLOW: return "Friendly floating book";
    case O_L_TABLE: return castle_pz::p2Solved() ? "Reading table" : "Reading table - the missing pages";
    case O_L_DUSTY: return "Dusty book";
    case O_L_MOUSE: return "Mouse hole";
    case O_L_SHELF: return "Sliding bookshelf";
    case O_L_STAIRS: return st().libStairOpen ? "Spiral staircase up to the tower" : "Spiral staircase";
    case O_L_DOOR_BACK: return "Back to the hall";
    case O_T_GEAR0: case O_T_GEAR1: case O_T_GEAR2: return "Gear - click to turn";
    case O_T_MIRROR0: case O_T_MIRROR1: return "Magic mirror - click to turn";
    case O_T_PENDULUM: return "Giant pendulum";
    case O_T_MECH: return "Central mechanism";
    case O_T_DOOR_BACK: return "Back to the library";
    case O_T_DOOR_FWD: return "Hidden door";
    case O_T_FURNITURE: return "Floating furniture";
    case O_F_SYM0: return "Brave heart - Courage";
    case O_F_SYM1: return "Blooming flower - Friendship";
    case O_F_SYM2: return "Golden key - Wisdom";
    default: return 0;
    }
}

int poke(int obj)
{
    using namespace castle_dlg;
    castle_fx::particles();
    switch (obj)
    {
    case O_H_CHAIR:
        chairFlee(castle_chara::posX(castle_chara::C_PIP));
        castle_chara::setMood(castle_chara::C_PIP, castle_chara::M_SURPRISE, 1.2f);
        return (g_chairClicks++ % 2 == 0) ? B_CHAIR_A : B_CHAIR_B;
    case O_H_RIDDLE: setRiddleExpression(1 + (int)(g_t * 3) % 3); return 0;
    case O_H_LORD: g_lordExpr = 2; g_lordT = 2.2f; castle_chara::setMood(castle_chara::C_FLICK, castle_chara::M_SURPRISE, 1.2f); return B_PORTRAIT_FACE;
    case O_H_LADY: g_ladyExpr = 3; g_ladyT = 2.2f; castle_fx::sparkleBurst(284, 440, 8, true); return 0;
    case O_H_FIRE: g_fireJ = 0; castle_fx::fireJump(820, 250); audio::play(audio::SFX_WHIRR); return B_FIREPLACE;
    case O_H_MIRROR: g_mirW = 2.0f; audio::play(audio::SFX_SPARKLE); return B_MIRROR_HALL;
    case O_H_CLOCK: g_clockSpin = 1.0f; audio::play(audio::SFX_TICK); return B_CLOCK;
    case O_H_CHANDELIER: g_chand = 1.0f; audio::play(audio::SFX_FLUTTER); castle_fx::sparkleBurst(470, 520, 10, true); return 0;
    case O_L_DUSTY: g_dusty = 1.0f; castle_fx::dust(790, 420, 12); audio::play(audio::SFX_FLUTTER); return B_DUST;
    case O_L_MOUSE: g_mouse = 3.5f; audio::play(audio::SFX_YIP); return B_MOUSEHOLE;
    case O_L_CHATTY: g_chatty = 2.5f; audio::play(audio::SFX_FLAP); return B_BOOK_CHATTY;
    case O_L_SHELF: g_shelfTarget = g_shelfTarget > 0.5f ? 0.0f : 1.0f; audio::play(audio::SFX_MECH); return g_shelfTarget > 0.5f ? B_SHELF : 0;
    case O_L_FOLLOW:
        g_followClicks++;
        castle_fx::sparkleBurst(libBookX(4), libBookY(4), 10, false);
        if (g_followClicks == 1) { g_follow = castle_chara::C_FLICK; audio::play(audio::SFX_FLAP); return 0; }
        g_follow = castle_chara::C_PIP; return B_BOOK_FOLLOW;
    case O_T_FURNITURE: g_furn = 1.0f; audio::play(audio::SFX_FLUTTER); return 0;
    default: return 0;
    }
}
}
