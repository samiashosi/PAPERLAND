// ============================================================
// village_environment.cpp - the Paper Village scenery
// Warm magical daytime; layered paper with soft offset shadows.
// ============================================================
#include <GL/freeglut.h>
#include <cmath>
#include <vector>

#include "shared/paper.h"
#include "chapters/chapter2/village_layout.h"
#include "chapters/chapter2/village_state.h"
#include "chapters/chapter2/village_environment.h"
#include "chapters/chapter2/village_effects.h"
#include "shared/audio.h"
#include <vector>

using namespace pl;
using namespace village;

namespace village_env
{
static float g_t = 0.0f;           // ambient clock (always runs; calm when the village sleeps)
static float g_wind = 0.0f;        // accumulated wind phase

// sway strength: nearly still while the clock is broken
static float swayAmt() { return 0.10f + 0.90f * st().worldLife; }

// ---- click reactions (all decorative, all time based) ----
struct Ripple { float x, y, t; };
static float g_flw[4][48];
static float g_treeShake[3], g_bushShake[6], g_cloudVel[4], g_cloudExtra[4], g_lampFlash[2], g_tuft[34];
static float g_sunPulse = 0.0f, g_signSwing = 0.0f;
static std::vector<Ripple> g_rip;

static void dec(float& v, float dt, float rate) { if (v > 0) { v -= dt * rate; if (v < 0) v = 0; } }

void init()
{
    g_t = 0.0f; g_wind = 0.0f;
    for (int b = 0; b < 4; b++) for (int i = 0; i < 48; i++) g_flw[b][i] = 0;
    for (int i = 0; i < 3; i++) g_treeShake[i] = 0;
    for (int i = 0; i < 6; i++) g_bushShake[i] = 0;
    for (int i = 0; i < 4; i++) { g_cloudVel[i] = 0; g_cloudExtra[i] = 0; }
    for (int i = 0; i < 2; i++) g_lampFlash[i] = 0;
    for (int i = 0; i < 34; i++) g_tuft[i] = 0;
    g_sunPulse = g_signSwing = 0; g_rip.clear();
}

void update(float dt)
{
    g_t += dt;
    g_wind += dt * (0.5f + 1.2f * st().worldLife);
    for (int b = 0; b < 4; b++) for (int i = 0; i < 48; i++) dec(g_flw[b][i], dt, 1.1f);
    for (int i = 0; i < 3; i++) dec(g_treeShake[i], dt, 0.8f);
    for (int i = 0; i < 6; i++) dec(g_bushShake[i], dt, 1.2f);
    for (int i = 0; i < 4; i++) { g_cloudExtra[i] += g_cloudVel[i] * dt; g_cloudVel[i] *= std::exp(-1.3f * dt); }
    for (int i = 0; i < 2; i++) dec(g_lampFlash[i], dt, 0.8f);
    for (int i = 0; i < 34; i++) dec(g_tuft[i], dt, 1.4f);
    dec(g_sunPulse, dt, 0.8f); dec(g_signSwing, dt, 0.7f);
    for (size_t i = 0; i < g_rip.size();) { g_rip[i].t += dt; if (g_rip[i].t > 1.6f) { g_rip[i] = g_rip.back(); g_rip.pop_back(); } else i++; }
}

// ------------------------------------------------------------
// helpers
// ------------------------------------------------------------
static float crest(float x, float base, float amp, float f1, float f2, float ph)
{
    return base + amp * std::sin(x * f1 + ph) + amp * 0.45f * std::sin(x * f2 + ph * 1.7f);
}

// A rolling paper hill: filled strip from the crest down to yBottom,
// with a darker cut edge and a soft shadow offset behind it.
static void hillLayer(float base, float amp, float f1, float f2, float ph,
                      const Col& top, const Col& bottom, float yBottom, float shadowA)
{
    const float STEP = 16.0f;
    // shadow
    glBegin(GL_TRIANGLE_STRIP);
    for (float x = L; x <= R + STEP; x += STEP)
    {
        float xx = x > R ? R : x;
        float y = crest(xx, base, amp, f1, f2, ph);
        glColor4f(0.1f, 0.12f, 0.05f, shadowA); glVertex2f(xx + 3, y - 4);
        glColor4f(0.1f, 0.12f, 0.05f, shadowA); glVertex2f(xx + 3, yBottom);
    }
    glEnd();
    glBegin(GL_TRIANGLE_STRIP);
    for (float x = L; x <= R + STEP; x += STEP)
    {
        float xx = x > R ? R : x;
        float y = crest(xx, base, amp, f1, f2, ph);
        glColor4f(top.r, top.g, top.b, top.a);       glVertex2f(xx, y);
        glColor4f(bottom.r, bottom.g, bottom.b, bottom.a); glVertex2f(xx, yBottom);
    }
    glEnd();
    // cut-paper edge highlight
    glLineWidth(1.5f);
    glColor4f(1.0f, 1.0f, 0.85f, 0.35f);
    glBegin(GL_LINE_STRIP);
    for (float x = L; x <= R + STEP; x += STEP)
    {
        float xx = x > R ? R : x;
        glVertex2f(xx, crest(xx, base, amp, f1, f2, ph));
    }
    glEnd();
    glLineWidth(1.0f);
}

// ------------------------------------------------------------
// sky
// ------------------------------------------------------------
struct CloudDef { float y, s, speed, off; };
static const CloudDef CL[4] = { { 520, 1.00f, 7.0f, 0.05f }, { 556, 0.72f, 4.5f, 0.38f },
                                { 488, 0.85f, 6.0f, 0.64f }, { 545, 1.05f, 3.5f, 0.88f } };
static void cloudPos(int i, float& x, float& y)
{
    float span = (R - L) + 240.0f;
    x = L - 120.0f + std::fmod(g_t * CL[i].speed + CL[i].off * span + g_cloudExtra[i], span);
    y = CL[i].y + std::sin(g_t * 0.3f + i * 1.7f) * 3.0f;
}

static void drawSky()
{
    float mid = HORIZON + (T - HORIZON) * 0.35f;
    rectGrad(L, HORIZON - 40, R, mid, Col(1.0f, 0.90f, 0.68f), Col(0.80f, 0.90f, 0.90f));
    rectGrad(L, mid, R, T, Col(0.80f, 0.90f, 0.90f), Col(0.47f, 0.76f, 0.93f));

    // warm sun with slowly turning paper rays
    float sx = 838, sy = 508;
    glow(sx, sy, 190 + 40 * g_sunPulse, Col(1.0f, 0.88f, 0.45f, 0.24f + 0.2f * g_sunPulse));
    glow(sx, sy, 95, Col(1.0f, 0.94f, 0.60f, 0.35f));
    for (int i = 0; i < 14; i++)
    {
        float a = g_t * 0.12f + g_sunPulse * g_sunPulse * 4.0f + i * 2.0f * PI / 14.0f;
        float r1 = 36, r2 = 54 + 4.0f * std::sin(g_t * 1.5f + i) + 14.0f * g_sunPulse;
        tri(sx + std::cos(a - 0.09f) * r1, sy + std::sin(a - 0.09f) * r1,
            sx + std::cos(a + 0.09f) * r1, sy + std::sin(a + 0.09f) * r1,
            sx + std::cos(a) * r2, sy + std::sin(a) * r2, Col(1.0f, 0.82f, 0.32f, 0.9f));
    }
    paperShadow(2, -3, 0.16f);
    circle(sx, sy, 31, Col(1.0f, 0.82f, 0.30f));
    noShadow();
    circle(sx, sy, 24, Col(1.0f, 0.92f, 0.52f));

    // layered clouds drifting right at a steady speed (time based)
    for (int i = 0; i < 4; i++)
    {
        float x, y; cloudPos(i, x, y);
        float s = CL[i].s;
        paperShadow(3, -4, 0.13f);
        Col w(1.0f, 0.99f, 0.93f, 0.97f);
        ellipse(x, y, 44 * s, 15 * s, w);
        circle(x - 22 * s, y + 10 * s, 20 * s, w);
        circle(x + 8 * s, y + 18 * s, 26 * s, w);
        circle(x + 32 * s, y + 8 * s, 18 * s, w);
        noShadow();
        ellipse(x, y - 6 * s, 38 * s, 7 * s, Col(0.88f, 0.93f, 0.97f, 0.8f));
    }
}

// ------------------------------------------------------------
// distant rooftops and hills
// ------------------------------------------------------------
static void drawDistantTown()
{
    // hazy little houses peeking over the farthest hill
    static const float xs[] = { 100, 150, 232, 300, 452, 560, 650, 706, 790, 850, 905 };
    static const float cols[][3] = { { 0.86f, 0.62f, 0.55f }, { 0.74f, 0.64f, 0.78f }, { 0.88f, 0.76f, 0.55f },
                                     { 0.66f, 0.74f, 0.84f }, { 0.84f, 0.66f, 0.60f }, { 0.80f, 0.70f, 0.82f } };
    for (int i = 0; i < 11; i++)
    {
        float x = xs[i], w = 15 + (i % 3) * 4.0f, h = 12 + (i % 4) * 3.0f;
        float base = crest(x, 322, 9, 0.011f, 0.027f, 0.4f) - 1.0f;
        Col wall = mix(Col(cols[i % 6][0], cols[i % 6][1], cols[i % 6][2]), Col(0.80f, 0.88f, 0.90f), 0.45f);
        Col roof = mix(shade(wall, 0.72f), Col(0.80f, 0.88f, 0.90f), 0.2f);
        rect(x - w, base, x + w, base + h, wall);
        tri(x - w - 3, base + h, x + w + 3, base + h, x, base + h + 12 + (i % 2) * 4, roof);
        rect(x - 2, base, x + 2, base + 6, shade(wall, 0.8f));
    }
}

static void drawDistantTrees()
{
    for (int i = 0; i < 16; i++)
    {
        float x = L + 20 + i * 56 + (i % 3) * 9;
        float y = crest(x, 318, 12, 0.014f, 0.031f, 1.2f) - 2.0f;
        float s = 0.8f + 0.3f * (i % 3);
        Col g = mix(Col(0.45f, 0.68f, 0.52f), Col(0.75f, 0.88f, 0.85f), 0.25f);
        rect(x - 1.5f * s, y, x + 1.5f * s, y + 8 * s, Col(0.55f, 0.45f, 0.35f));
        circle(x, y + 13 * s, 9 * s, g);
        circle(x - 5 * s, y + 9 * s, 6 * s, shade(g, 0.94f));
    }
}

static void drawHillsAndGround()
{
    hillLayer(356, 26, 0.0075f, 0.019f, 0.3f, Col(0.66f, 0.82f, 0.82f), Col(0.62f, 0.80f, 0.74f), 290, 0.10f);
    drawDistantTown();
    hillLayer(330, 18, 0.0095f, 0.023f, 1.4f, Col(0.56f, 0.76f, 0.62f), Col(0.60f, 0.78f, 0.56f), 270, 0.12f);
    drawDistantTrees();
    hillLayer(304, 11, 0.012f, 0.029f, 2.2f, Col(0.62f, 0.80f, 0.52f), Col(0.58f, 0.76f, 0.46f), 250, 0.14f);

    // village ground
    rectGrad(L, B, R, 316, Col(0.50f, 0.69f, 0.37f), Col(0.72f, 0.83f, 0.47f));
    // darker foreground paper layer
    hillLayer(128, 8, 0.012f, 0.03f, 0.9f, Col(0.40f, 0.62f, 0.34f), Col(0.34f, 0.55f, 0.30f), B, 0.14f);

    // the raised hill carrying the windmill
    paperShadow(5, -6, 0.2f);
    dome(WIND_X + 25, 246, 178, 78, Col(0.60f, 0.78f, 0.45f));
    noShadow();
    dome(WIND_X + 30, 246, 150, 56, Col(0.67f, 0.84f, 0.49f));
    ellipse(WIND_X + 60, 262, 60, 8, Col(1, 1, 0.85f, 0.18f));   // sunlit ridge
}

void drawBackground()
{
    scissor(L, B, R, T);
    drawSky();
    drawHillsAndGround();
}

// ------------------------------------------------------------
// river, paths
// ------------------------------------------------------------
float riverX(float y) { float u = 262.0f - y; return 318.0f + 0.30f * u + 14.0f * std::sin(0.03f * u); }
float riverWidth(float y) { float u = clamp01((262.0f - y) / 162.0f); return lerp(24.0f, 54.0f, u); }
float groundTop() { return 316.0f; }

static void riverStrip(float extra, const Col& cl, const Col& cr, float ox, float oy)
{
    glBegin(GL_QUAD_STRIP);
    for (float y = 266; y >= B - 4; y -= 6)
    {
        float x = riverX(y), w = (riverWidth(y) + extra) * 0.5f;
        glColor4f(cl.r, cl.g, cl.b, cl.a); glVertex2f(x - w + ox, y + oy);
        glColor4f(cr.r, cr.g, cr.b, cr.a); glVertex2f(x + w + ox, y + oy);
    }
    glEnd();
}

static void cobbledPath(const float* pts, int n, float width)
{
    paperShadow(2, -3, 0.16f);
    ribbon(pts, n, width, Col(0.84f, 0.71f, 0.50f));
    noShadow();
    ribbon(pts, n, width - 6, Col(0.90f, 0.79f, 0.58f));
    // individual cobblestones along the path
    for (int i = 0; i + 1 < n; i++)
    {
        float x1 = pts[2 * i], y1 = pts[2 * i + 1], x2 = pts[2 * i + 2], y2 = pts[2 * i + 3];
        float len = std::sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
        int steps = (int)(len / 12.0f);
        for (int k = 0; k < steps; k++)
        {
            float u = (k + 0.5f) / steps;
            float seed = std::sin((i * 31 + k) * 12.9898f) * 43758.5453f; seed -= std::floor(seed);
            float px = lerp(x1, x2, u) + (seed - 0.5f) * (width - 10);
            float py = lerp(y1, y2, u) + (std::sin(seed * 40) * 3.0f);
            float c = 0.78f + 0.12f * seed;
            ellipse(px, py, 5.0f + seed * 2.5f, 2.6f + seed, Col(c * 1.04f, c * 0.92f, c * 0.74f));
        }
    }
}

void drawRiverAndPaths()
{
    // river: shadow, banks, water
    riverStrip(16.0f, Col(0.1f, 0.1f, 0.05f, 0.18f), Col(0.1f, 0.1f, 0.05f, 0.18f), 3, -3);
    riverStrip(12.0f, Col(0.74f, 0.62f, 0.42f), Col(0.74f, 0.62f, 0.42f), 0, 0);
    riverStrip(0.0f, Col(0.40f, 0.72f, 0.90f), Col(0.30f, 0.62f, 0.86f), 0, 0);

    // flowing highlights + small ripples (time based, always flowing)
    for (int k = 0; k < 8; k++)
    {
        float u = std::fmod(g_t * 0.09f + k / 8.0f, 1.0f);
        float y = 262.0f - u * 160.0f;
        float lat = std::sin(k * 2.7f) * 0.30f;
        float x = riverX(y) + lat * riverWidth(y);
        float a = std::sin(u * PI);
        float seg[] = { x - 5, y + 5, x, y, x + 5, y - 5 };
        ribbon(seg, 3, 2.0f, Col(1, 1, 1, 0.55f * a));
    }
    for (int k = 0; k < 5; k++)
    {
        float u = std::fmod(g_t * 0.25f + k * 0.2f, 1.0f);
        float y = 240 - k * 28;
        float x = riverX(y) + std::sin(k * 1.9f) * 8;
        ring(x, y, 3 + 7 * u, 4 + 7 * u, Col(1, 1, 1, 0.35f * (1 - u)));
    }
    // reeds and bank stones
    for (int side = -1; side <= 1; side += 2)
        for (int i = 0; i < 6; i++)
        {
            float y = 250 - i * 26;
            float x = riverX(y) + side * (riverWidth(y) * 0.5f + 9 + (i % 2) * 3);
            float sway = std::sin(g_wind * 1.4f + i + side) * 3.0f * swayAmt();
            float rp[] = { x, y, x + sway * 0.5f, y + 13, x + sway, y + 26 };
            ribbonTaper(rp, 3, 2.6f, 1.0f, Col(0.32f, 0.58f, 0.32f));
            ellipse(x + sway, y + 23, 2.2f, 6.0f, Col(0.52f, 0.34f, 0.18f));
            ellipse(x - side * 7, y - 5, 6, 3.5f, Col(0.66f, 0.64f, 0.58f));
        }

    // cobbled paths: main street to the tower door, left over the bridge, right to the market
    static const float mainP[] = { 500, 96, 497, 130, 502, 175, 500, 215, 500, 258 };
    cobbledPath(mainP, 5, 54);
    static const float leftP[] = { 478, 172, 440, 186, 400, 196, 351, 200, 300, 212, 258, 240, 222, 270, 200, 289 };
    cobbledPath(leftP, 8, 24);
    static const float rightP[] = { 522, 172, 570, 184, 620, 196, 670, 206, 720, 214 };
    cobbledPath(rightP, 5, 24);

    // ripples from clicks on the water
    for (size_t i = 0; i < g_rip.size(); i++)
    {
        const Ripple& r = g_rip[i];
        float k = r.t / 1.6f, a = 1.0f - k;
        for (int q = 0; q < 3; q++)
        {
            float kk = clamp01(k * 1.4f - q * 0.18f);
            if (kk <= 0) continue;
            ring(r.x, r.y, 4 + kk * 30, 5.5f + kk * 30, Col(1.0f, 1.0f, 1.0f, 0.55f * (1 - kk) * a));
        }
    }
}

// ------------------------------------------------------------
// bridge
// ------------------------------------------------------------
void drawBridge()
{
    float cx = BRIDGE_X, cy = BRIDGE_Y;
    float hw = 56;
    ellipse(cx + 3, cy - 14, hw + 8, 6, Col(0.1f, 0.1f, 0.05f, 0.18f));
    // stone arch body
    paperShadow(4, -4, 0.22f);
    rectGrad(cx - hw, cy - 12, cx + hw, cy + 12, Col(0.62f, 0.58f, 0.52f), Col(0.80f, 0.76f, 0.68f));
    noShadow();
    // arch opening showing the water below
    dome(cx, cy - 12, 30, 20, Col(0.28f, 0.58f, 0.84f));
    dome(cx, cy - 12, 24, 15, Col(0.40f, 0.72f, 0.90f));
    ring(cx, cy - 12, 30, 33, Col(0.58f, 0.54f, 0.48f));
    // stone course lines
    for (int i = 0; i < 5; i++)
        line(cx - hw + 10 + i * 24, cy + 3, cx - hw + 22 + i * 24, cy + 3, 1.2f, Col(0.5f, 0.46f, 0.4f, 0.5f));
    // top deck and railing
    rect(cx - hw - 4, cy + 12, cx + hw + 4, cy + 17, Col(0.84f, 0.80f, 0.72f));
    for (int i = 0; i < 6; i++)
        rect(cx - hw + 3 + i * 21.0f, cy + 17, cx - hw + 7 + i * 21.0f, cy + 30, Col(0.52f, 0.34f, 0.20f));
    rect(cx - hw - 2, cy + 28, cx + hw + 2, cy + 32, Col(0.60f, 0.40f, 0.24f));
    // small lantern on each end post
    for (int s = -1; s <= 1; s += 2)
    {
        float lx = cx + s * (hw + 1);
        rect(lx - 2, cy + 17, lx + 2, cy + 40, Col(0.48f, 0.30f, 0.18f));
        circle(lx, cy + 44, 5.5f, Col(1.0f, 0.86f, 0.45f));
        glow(lx, cy + 44, 16, Col(1.0f, 0.88f, 0.5f, 0.25f + 0.2f * st().worldLife));
    }
}

// ------------------------------------------------------------
// trees and bushes
// ------------------------------------------------------------
static void paperTree(float x, float base, float s, int kind, int id)
{
    float sk = g_treeShake[id];
    float w1 = std::sin(g_wind * 1.3f + x * 0.05f) * 2.0f * s * swayAmt() + std::sin(g_t * 24.0f) * 6.0f * s * sk * sk;
    float w2 = std::sin(g_wind * 1.7f + x * 0.05f + 1.0f) * 1.5f * s * swayAmt() + std::sin(g_t * 21.0f + 1.0f) * 5.0f * s * sk * sk;
    Col trunk(0.50f, 0.32f, 0.18f), g0(0.26f, 0.55f, 0.32f), g1(0.34f, 0.65f, 0.36f), g2(0.46f, 0.76f, 0.40f);
    if (kind == 1) { g0 = Col(0.30f, 0.56f, 0.40f); g1 = Col(0.38f, 0.66f, 0.44f); g2 = Col(0.52f, 0.78f, 0.50f); }
    ellipse(x + 4 * s, base - 1, 22 * s, 5 * s, Col(0.1f, 0.18f, 0.05f, 0.2f));
    paperShadow(3 * s, -3 * s, 0.22f);
    float tp[] = { x - 9 * s, base, x + 9 * s, base, x + 4 * s, base + 24 * s, x + 4 * s, base + 52 * s, x - 4 * s, base + 52 * s, x - 4 * s, base + 24 * s };
    poly(tp, 6, trunk);
    circle(x - 18 * s + w1 * 0.5f, base + 62 * s, 20 * s, g0);
    circle(x + 18 * s + w1 * 0.5f, base + 64 * s, 21 * s, g0);
    circle(x + w2, base + 78 * s, 30 * s, g1);
    noShadow();
    rect(x + 1 * s, base, x + 9 * s, base + 24 * s, Col(0.38f, 0.23f, 0.12f, 0.5f));
    circle(x - 8 * s + w2, base + 86 * s, 18 * s, g2);
    circle(x + 16 * s + w2, base + 76 * s, 12 * s, g2);
    for (int i = 0; i < 5; i++)
        circle(x + std::cos(i * 1.3f) * 17 * s + w2, base + (74 + std::sin(i * 2.0f) * 10) * s, 2.0f * s, Col(1, 1, 0.8f, 0.2f));
}

static void bush(float x, float y, float s, int id)
{
    float bk = g_bushShake[id];
    float w = std::sin(g_wind * 1.5f + x * 0.1f) * 1.2f * s * swayAmt() + std::sin(g_t * 26.0f) * 4.0f * s * bk * bk;
    y += std::fabs(std::sin(bk * 9.0f)) * 5.0f * bk;
    paperShadow(2, -2, 0.18f);
    circle(x - 9 * s, y + 7 * s, 10 * s, Col(0.30f, 0.60f, 0.34f));
    circle(x + 9 * s, y + 7 * s, 10 * s, Col(0.30f, 0.60f, 0.34f));
    circle(x + w, y + 12 * s, 12 * s, Col(0.38f, 0.70f, 0.38f));
    noShadow();
    circle(x - 3 * s + w, y + 15 * s, 4.5f * s, Col(1.0f, 0.55f, 0.62f));
    circle(x + 7 * s + w, y + 11 * s, 3.5f * s, Col(1.0f, 0.85f, 0.40f));
}

void drawTreesBehind()
{
    paperTree(92, 236, 0.80f, 0, 0);
    paperTree(668, 238, 0.74f, 1, 1);
    paperTree(268, 252, 0.58f, 1, 2);
    bush(446, 262, 0.8f, 0);
    bush(558, 262, 0.85f, 1);
    bush(126, 222, 0.8f, 2);
    bush(300, 246, 0.7f, 3);
}

// ------------------------------------------------------------
// foreground: fences, lamps, barrels, bench, signpost, flower beds
// ------------------------------------------------------------
static void fence(float x1, float x2, float y)
{
    paperShadow(1.5f, -1.5f, 0.2f);
    for (float x = x1; x <= x2; x += 14)
    {
        float h = 22;
        tri(x - 4, y + h, x + 4, y + h, x, y + h + 5, Col(0.80f, 0.60f, 0.38f));
        rect(x - 4, y, x + 4, y + h, Col(0.80f, 0.60f, 0.38f));
    }
    noShadow();
    rect(x1 - 4, y + 5, x2 + 4, y + 9, Col(0.66f, 0.46f, 0.28f));
    rect(x1 - 4, y + 15, x2 + 4, y + 19, Col(0.66f, 0.46f, 0.28f));
}

static void lamp(float x, float y, int id)
{
    float fl = g_lampFlash[id];
    float glowA = 0.22f + 0.30f * st().marketLife + 0.30f * st().clockLife + 0.5f * fl;
    paperShadow(2, -2, 0.2f);
    rect(x - 2.5f, y, x + 2.5f, y + 62, Col(0.26f, 0.24f, 0.26f));
    rect(x - 6, y, x + 6, y + 6, Col(0.30f, 0.28f, 0.30f));
    noShadow();
    glow(x, y + 70, 26 + 30 * fl, Col(1.0f, 0.88f, 0.5f, glowA));
    roundRect(x - 7, y + 60, x + 7, y + 80, 4, Col(1.0f, 0.88f, 0.48f));
    tri(x - 9, y + 80, x + 9, y + 80, x, y + 90, Col(0.30f, 0.28f, 0.30f));
}

static void barrel(float x, float y, float s)
{
    paperShadow(2, -2, 0.2f);
    roundRect(x - 11 * s, y, x + 11 * s, y + 26 * s, 6 * s, Col(0.64f, 0.42f, 0.24f));
    noShadow();
    rect(x - 11 * s, y + 6 * s, x + 11 * s, y + 9 * s, Col(0.40f, 0.30f, 0.24f));
    rect(x - 11 * s, y + 17 * s, x + 11 * s, y + 20 * s, Col(0.40f, 0.30f, 0.24f));
}

static void bench(float x, float y)
{
    paperShadow(2, -2, 0.2f);
    rect(x - 26, y + 14, x + 26, y + 19, Col(0.72f, 0.50f, 0.30f));
    rect(x - 26, y + 24, x + 26, y + 29, Col(0.72f, 0.50f, 0.30f));
    rect(x - 24, y, x - 20, y + 15, Col(0.50f, 0.34f, 0.20f));
    rect(x + 20, y, x + 24, y + 15, Col(0.50f, 0.34f, 0.20f));
    noShadow();
}

static void signpost(float x, float y)
{
    paperShadow(2, -2, 0.2f);
    rect(x - 3, y, x + 3, y + 60, Col(0.52f, 0.34f, 0.20f));
    noShadow();
    // three arrow boards
    struct A { float dy; int dir; const char* t; };
    static const A a[] = { { 46, -1, "Windmill" }, { 33, 1, "Market" }, { 20, -1, "Bridge" } };
    for (int i = 0; i < 3; i++)
    {
        float y0 = y + a[i].dy, d = (float)a[i].dir;
        float swg = std::sin(g_t * 16.0f + i * 1.3f) * 4.0f * g_signSwing * g_signSwing * d;
        float x0 = x + d * 2, x1 = x + d * 50 + swg;
        paperShadow(1.5f, -1.5f, 0.2f);
        float p[] = { x0, y0 - 6, x1 - d * 8, y0 - 6, x1, y0, x1 - d * 8, y0 + 6, x0, y0 + 6 };
        poly(p, 5, Col(0.82f, 0.62f, 0.38f));
        noShadow();
        float tw = (float)textWidth(a[i].t, GLUT_BITMAP_HELVETICA_10);
        text((x0 + x1) * 0.5f - tw * 0.5f - d * 2, y0 - 3, a[i].t, GLUT_BITMAP_HELVETICA_10, Col(0.32f, 0.18f, 0.10f));
    }
}

static void flowerBed(float x0, float x1, float y, int bed)
{
    static const Col pet[] = { Col(1.0f, 0.48f, 0.57f), Col(1.0f, 0.83f, 0.34f), Col(0.82f, 0.64f, 0.96f), Col(1.0f, 0.95f, 0.86f), Col(0.55f, 0.72f, 1.0f) };
    int n = (int)((x1 - x0) / 20);
    for (int i = 0; i < n; i++)
    {
        float x = x0 + i * 20 + (i % 3) * 3;
        float yy = y + (i % 3) * 5;
        float ph = i * 0.9f;
        float wg = g_flw[bed][i];
        float sway = std::sin(g_wind * 1.6f + ph) * 3.0f * swayAmt() + std::sin(g_t * 22.0f + i) * 7.0f * wg * wg;
        float hx = x + sway, hy = yy + 20 + std::sin(wg * 3.14159f) * 5.0f;
        float st_[] = { x, yy, x + sway * 0.4f, yy + 10, hx, hy };
        ribbon(st_, 3, 1.8f, Col(0.26f, 0.55f, 0.28f));
        leafShape(x, yy + 6, 9, 4, 30, Col(0.32f, 0.64f, 0.32f));
        leafShape(x, yy + 8, 9, 4, 150, Col(0.30f, 0.60f, 0.30f));
        const Col& c = pet[i % 5];
        for (int p = 0; p < 5; p++)
        {
            float a = p * 2 * PI / 5 + ph * 0.2f * swayAmt();
            circle(hx + std::cos(a) * 4.2f, hy + std::sin(a) * 4.2f, 3.6f, c);
        }
        circle(hx, hy, 2.6f, Col(1.0f, 0.80f, 0.28f));
    }
}

static bool tuftPos(int i, float& x, float& y, float& seed)
{
    seed = std::sin(i * 12.9898f) * 43758.5453f; seed -= std::floor(seed);
    float seed2 = std::sin(i * 78.233f) * 43758.5453f; seed2 -= std::floor(seed2);
    x = L + 14 + seed * (R - L - 28); y = B + 6 + seed2 * 120;
    if (std::fabs(x - 500) < 40 && y < 262) return false;                 // keep the path clear
    float rx = riverX(y), rw = riverWidth(y) * 0.5f + 14;
    if (y < 266 && std::fabs(x - rx) < rw) return false;                  // not on the river
    return true;
}

static void grassTufts()
{
    for (int i = 0; i < 34; i++)
    {
        float x, y, seed;
        if (!tuftPos(i, x, y, seed)) continue;
        float tw = g_tuft[i];
        float sw = (std::sin(g_wind * 1.1f - x * 0.012f) * 2.4f + std::sin(g_wind * 2.1f + i) * 0.9f) * swayAmt() + std::sin(g_t * 20.0f + i) * 5.0f * tw * tw;
        for (int b = 0; b < 4; b++)
        {
            float f = b - 1.5f, hh = 7 + 3 * std::fabs(std::sin(seed * 40 + b));
            Col c = (b % 2) ? Col(0.24f, 0.52f, 0.28f) : Col(0.32f, 0.62f, 0.34f);
            tri(x + f * 2.4f - 1.4f, y, x + f * 2.4f + 1.4f, y, x + f * 3 + sw, y + hh, c);
        }
    }
}

void drawForeground()
{
    grassTufts();
    lamp(432, 196, 0);
    lamp(568, 196, 1);
    barrel(444, 226, 0.9f);
    barrel(666, 214, 0.85f);
    barrel(684, 214, 0.75f);
    signpost(452, 128);
    bench(232, 130);
    fence(96, 215, 124);
    fence(612, 700, 112);
    flowerBed(80, 330, 106, 0);
    flowerBed(392, 468, 104, 1);
    flowerBed(532, 608, 104, 2);
    flowerBed(700, 920, 104, 3);
    bush(116, 118, 0.9f, 4);
    bush(900, 140, 0.9f, 5);
}

// ------------------------------------------------------------
// hover + click reactions: one code path, react=false only reports
// ------------------------------------------------------------
static const Col PET[5] = { Col(1.0f, 0.48f, 0.57f), Col(1.0f, 0.83f, 0.34f), Col(0.82f, 0.64f, 0.96f), Col(1.0f, 0.95f, 0.86f), Col(0.55f, 0.72f, 1.0f) };

static const char* probe(float mx, float my, bool react)
{
    fx::ParticleSystem& ps = village_fx::particles();
    // sun
    if (std::hypot(mx - 838, my - 508) < 60)
    {
        if (react) { g_sunPulse = 1.0f; village_fx::sparkleBurst(838, 508, 26, true); audio::play(audio::SFX_SPARKLE); }
        return "Sun";
    }
    // clouds
    for (int i = 0; i < 4; i++)
    {
        float cx, cy; cloudPos(i, cx, cy);
        if (inEllipse(mx, my, cx + 5, cy + 8, 54 * CL[i].s, 26 * CL[i].s))
        {
            if (react) { g_cloudVel[i] = 150.0f; ps.mist(cx, cy, 6); audio::play(audio::SFX_FLUTTER); }
            return "Cloud";
        }
    }
    // lamps
    static const float lx[2] = { 432, 568 };
    for (int i = 0; i < 2; i++)
        if (std::hypot(mx - lx[i], my - 270) < 26)
        {
            if (react) { g_lampFlash[i] = 1.0f; ps.motes(lx[i], 270, 6, Col(1.0f, 0.9f, 0.5f), 24); audio::play(audio::SFX_TICK); }
            return "Lamp";
        }
    // signpost
    if (inRect(mx, my, 452 - 56, 128, 452 + 56, 190))
    {
        if (react) { g_signSwing = 1.0f; audio::play(audio::SFX_MECH); }
        return "Signpost";
    }
    // flowers
    static const float bx0[4] = { 80, 392, 532, 700 }, bx1[4] = { 330, 468, 608, 920 }, by[4] = { 106, 104, 104, 104 };
    bool hit = false;
    for (int b = 0; b < 4 && !hit; b++)
    {
        int n = (int)((bx1[b] - bx0[b]) / 20);
        for (int i = 0; i < n && i < 48; i++)
        {
            float x = bx0[b] + i * 20 + (i % 3) * 3, hy = by[b] + (i % 3) * 5 + 20;
            if (std::hypot(mx - x, my - hy) < 17) hit = true;
        }
    }
    if (hit)
    {
        if (react)
        {
            for (int b = 0; b < 4; b++)
            {
                int n = (int)((bx1[b] - bx0[b]) / 20);
                for (int i = 0; i < n && i < 48; i++)
                {
                    float x = bx0[b] + i * 20 + (i % 3) * 3, hy = by[b] + (i % 3) * 5 + 20;
                    float d = std::hypot(mx - x, my - hy);
                    if (d < 70) { float w = 1.0f - d / 70.0f; if (w > g_flw[b][i]) g_flw[b][i] = w; }
                    if (d < 17) { const Col& c = PET[i % 5]; ps.sparkles(x, hy, 8, c, 70, 5); ps.leaf(x, hy + 6, B + 4); }
                }
            }
            village_fx::exciteButterflies(mx, my);
            audio::play(audio::SFX_BLOOM);
        }
        return "Flowers";
    }
    // trees
    static const float tx[3] = { 92, 668, 268 }, tb[3] = { 236, 238, 252 }, ts[3] = { 0.80f, 0.74f, 0.58f };
    for (int i = 0; i < 3; i++)
        if (inEllipse(mx, my, tx[i], tb[i] + 72 * ts[i], 44 * ts[i], 40 * ts[i]) || inRect(mx, my, tx[i] - 9 * ts[i], tb[i], tx[i] + 9 * ts[i], tb[i] + 52 * ts[i]))
        {
            if (react)
            {
                g_treeShake[i] = 1.0f;
                for (int k = 0; k < 7; k++) ps.leaf(tx[i] + rnd(-34, 34) * ts[i], tb[i] + (60 + rnd(0, 30)) * ts[i], tb[i] - 4 + rnd(-6, 6));
                audio::play(audio::SFX_TREE);
            }
            return "Tree";
        }
    // bushes
    static const float bsx[6] = { 446, 558, 126, 300, 116, 900 }, bsy[6] = { 262, 262, 222, 246, 118, 140 }, bss[6] = { 0.8f, 0.85f, 0.8f, 0.7f, 0.9f, 0.9f };
    for (int i = 0; i < 6; i++)
        if (inEllipse(mx, my, bsx[i], bsy[i] + 10 * bss[i], 22 * bss[i], 15 * bss[i]))
        {
            if (react) { g_bushShake[i] = 1.0f; ps.sparkles(bsx[i], bsy[i] + 14, 6, Col(1.0f, 0.7f, 0.75f), 60, 5); ps.leaf(bsx[i], bsy[i] + 18, bsy[i] - 2); audio::play(audio::SFX_BLOOM); }
            return "Bush";
        }
    // river
    if (my > 110 && my < 258 && std::fabs(my - 190) > 18 && std::fabs(mx - riverX(my)) < riverWidth(my) * 0.5f)
    {
        if (react)
        {
            Ripple r; r.x = mx; r.y = my; r.t = 0; g_rip.push_back(r);
            ps.drops(mx, my, 8); audio::play(audio::SFX_SPLASH);
        }
        return "River";
    }
    // grass
    for (int i = 0; i < 34; i++)
    {
        float x, y, sd;
        if (!tuftPos(i, x, y, sd)) continue;
        if (std::hypot(mx - x, my - (y + 5)) < 24)
        {
            if (react)
            {
                for (int k = 0; k < 34; k++) { float xx, yy, s2; if (tuftPos(k, xx, yy, s2)) { float d = std::hypot(x - xx, y - yy); if (d < 110) g_tuft[k] = std::max(g_tuft[k], 1.0f - d / 110.0f); } }
                ps.leaf(x, y + 8, y - 3);
            }
            return "Grass";
        }
    }
    return 0;
}

const char* hover(float x, float y) { return probe(x, y, false); }
bool poke(float x, float y) { return probe(x, y, true) != 0; }

void drawStageFrame()
{
    scissorOff();
    glColor4f(0.55f, 0.38f, 0.22f, 0.95f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(L, B); glVertex2f(R, B); glVertex2f(R, T); glVertex2f(L, T);
    glEnd();
    glLineWidth(1.0f);
}
} // namespace village_env
