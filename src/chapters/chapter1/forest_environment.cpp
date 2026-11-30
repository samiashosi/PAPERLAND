// ============================================================
// forest_environment.cpp - Chapter 1 Zone 1: sky, hills, ground (init + update)
// ============================================================
#include <GL/freeglut.h>
#include <cmath>
#include <vector>

#include "chapters/chapter1/forest_environment.h"
#include "chapters/chapter1/forest_environment_internal.h"
#include "chapters/chapter1/forest_effects.h"
#include "chapters/chapter1/forest_layout.h"

using namespace pl;

namespace env
{
// ------------------------------------------------------------
// palette
// ------------------------------------------------------------
const Col HAZE(0.88f, 0.94f, 0.88f, 1.0f);

Col hazeMix(const Col& c, float lightness)     // 0 = full color, 1 = hazy
{
    return mix(c, HAZE, clamp01(lightness));
}

// ------------------------------------------------------------
// state
// ------------------------------------------------------------
std::vector<TreeDef> g_trees;
float g_wfBoost = 0.0f;

struct Tuft { float x, y, s; };
static std::vector<Tuft> g_tufts;

void initEnvironment()
{
    g_trees.clear();
    // back to front (higher baseY = further away)
    TreeDef t[] = {
        { 585, 292, 0.78f, 0, 1.0f, false },    // pine right of river (far)
        { 400, 290, 0.80f, 1, 1.0f, false },    // oak by the bridge (far)
        {  92, 282, 0.95f, 0, 1.0f, false },    // pine left edge
        { 662, 270, 1.00f, 1, 1.0f, false },    // oak hiding the ancient leaf
    };
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); i++) g_trees.push_back(t[i]);

    g_tufts.clear();
    seedRandom(77);
    for (int i = 0; i < 70; i++)
    {
        Tuft u;
        u.x = rnd(layout::L + 10, layout::R - 10);
        u.y = rnd(layout::B + 12, layout::HORIZON - 14);
        u.s = 0.6f + (1.0f - (u.y - layout::B) / (layout::HORIZON - layout::B)) * 0.8f;
        g_tufts.push_back(u);
    }
    g_wfBoost = 0.0f;
}

void updateEnvironment(float dt)
{
    if (g_wfBoost > 0.0f) g_wfBoost = g_wfBoost - dt < 0.0f ? 0.0f : g_wfBoost - dt;
    for (size_t i = 0; i < g_trees.size(); i++)
    {
        TreeDef& t = g_trees[i];
        if (t.folding)
        {
            t.fold += dt / 1.7f;
            if (t.fold >= 1.0f) { t.fold = 1.0f; t.folding = false; }
        }
    }
}

// ------------------------------------------------------------
// helpers
// ------------------------------------------------------------
// Terrain: region between a flat baseline and a wavy crest
static void terrain(const std::vector<float>& crest, float x0, float step,
                    float baseY, const Col& cBottom, const Col& cTop,
                    float shadowA)
{
    int n = (int)crest.size();
    if (shadowA > 0.0f)
    {
        glColor4f(0.08f, 0.05f, 0.02f, shadowA);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i < n; i++)
        {
            glVertex2f(x0 + i * step + 2.5f, crest[i] - 3.0f);
            glVertex2f(x0 + i * step + 2.5f, baseY);
        }
        glEnd();
    }
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i < n; i++)
    {
        glColor4f(cTop.r, cTop.g, cTop.b, cTop.a);
        glVertex2f(x0 + i * step, crest[i]);
        glColor4f(cBottom.r, cBottom.g, cBottom.b, cBottom.a);
        glVertex2f(x0 + i * step, baseY);
    }
    glEnd();
}

static std::vector<float> makeCrest(float base, float a1, float f1, float p1,
                                    float a2, float f2, float p2)
{
    std::vector<float> c;
    for (float x = layout::L; x <= layout::R + 0.1f; x += 8.0f)
        c.push_back(base + a1 * std::sin(x * f1 + p1) + a2 * std::sin(x * f2 + p2));
    return c;
}

// rise a layer from its baseline
static void riseBegin(float baseY, float a)
{
    glPushMatrix();
    glTranslatef(0, baseY, 0);
    glScalef(1.0f, easeOutBack(clamp01(a)), 1.0f);
    glTranslatef(0, -baseY, 0);
}
static void riseEnd() { glPopMatrix(); }

// ------------------------------------------------------------
// ZONE 1 - sky, sun, clouds
// ------------------------------------------------------------
void drawSky(float a)
{
    if (a <= 0.0f) return;
    float top = layout::HORIZON - 40.0f;
    float h = (layout::T - top) * smooth(a);
    // paper shadow under the backdrop panel
    rect(layout::L + 3, top - 3, layout::R + 3, top + h - 3, Col(0.1f, 0.06f, 0.02f, 0.25f * a));
    // three-stop gradient: warm horizon -> pale blue -> clear blue, no visible banding
    float m1 = top + h * 0.38f;
    rectGrad(layout::L, top, layout::R, m1, Col(1.0f, 0.97f, 0.80f), Col(0.78f, 0.90f, 0.93f));
    rectGrad(layout::L, m1, layout::R, top + h, Col(0.78f, 0.90f, 0.93f), Col(0.55f, 0.80f, 0.95f));
    // soft sunlight wash spreading from the sun
    glow(178, 518, 300.0f * smooth(a), Col(1.0f, 0.92f, 0.60f, 0.12f * a));
}

void drawSun(float a)
{
    if (a <= 0.0f) return;
    float t = now();
    float cx = 178, cy = 518;
    float s = easeOutBack(a);
    glow(cx, cy, 120.0f * s, Col(1.0f, 0.90f, 0.45f, 0.55f * a));
    glow(cx, cy, 70.0f * s, Col(1.0f, 0.95f, 0.6f, 0.6f * a));
    // rotating paper rays
    for (int i = 0; i < 14; i++)
    {
        float an = t * 0.25f + i * 2.0f * PI / 14.0f;
        float r1 = 38.0f * s, r2 = (60.0f + 6.0f * std::sin(t * 2.0f + i)) * s;
        tri(cx + std::cos(an - 0.09f) * r1, cy + std::sin(an - 0.09f) * r1,
            cx + std::cos(an + 0.09f) * r1, cy + std::sin(an + 0.09f) * r1,
            cx + std::cos(an) * r2, cy + std::sin(an) * r2,
            Col(1.0f, 0.82f, 0.30f, 0.9f * a));
    }
    paperShadow(2, -3, 0.18f);
    circle(cx, cy, 34.0f * s, Col(1.0f, 0.80f, 0.28f));
    noShadow();
    circle(cx, cy, 26.0f * s, Col(1.0f, 0.90f, 0.48f));
}

void drawClouds(float a)
{
    if (a <= 0.0f) return;
    float t = now();
    struct C { float y, s, speed, off; };
    static const C cl[] = {
        { 505, 1.00f, 9.0f, 0.00f }, { 548, 0.75f, 6.0f, 0.35f },
        { 470, 0.85f, 7.5f, 0.62f }, { 535, 1.10f, 5.0f, 0.86f } };
    float span = (layout::R - layout::L) + 220.0f;
    for (int i = 0; i < 4; i++)
    {
        float x = layout::L - 110.0f + std::fmod(t * cl[i].speed + cl[i].off * span, span);
        float s = cl[i].s * (0.6f + 0.4f * easeOutCubic(a)) * (1.0f + 0.02f * std::sin(t * 0.5f + i));   // slow "breathing"
        float y = cl[i].y + std::sin(t * 0.3f + i * 1.9f) * 3.0f;
        paperShadow(3, -4, 0.14f);
        Col w(1.0f, 1.0f, 1.0f, 0.96f * a);
        ellipse(x, y, 44 * s, 15 * s, w);
        circle(x - 22 * s, y + 10 * s, 20 * s, w);
        circle(x + 8 * s, y + 18 * s, 26 * s, w);
        circle(x + 32 * s, y + 8 * s, 18 * s, w);
        circle(x - 38 * s, y + 2 * s, 11 * s, w);
        noShadow();
        // layered paper shading: cool underside, warm sunlit top edge
        ellipse(x, y - 6 * s, 38 * s, 7 * s, Col(0.85f, 0.92f, 0.98f, 0.8f * a));
        ellipse(x + 8 * s, y + 25 * s, 16 * s, 5 * s, Col(1.0f, 0.98f, 0.86f, 0.55f * a));
    }
}

// ------------------------------------------------------------
// ZONE 1 - mountains, hills, distant trees
// ------------------------------------------------------------
void drawMountains(float a)
{
    if (a <= 0.0f) return;
    struct M { float x, w, h; };
    static const M far_[] = { { 190, 340, 190 }, { 450, 400, 232 }, { 710, 350, 205 }, { 900, 270, 150 } };
    static const M mid_[] = { { 110, 260, 135 }, { 330, 310, 168 }, { 590, 300, 138 }, { 810, 340, 172 } };
    float base = layout::HORIZON - 4.0f;

    for (int i = 0; i < 4; i++)
    {
        float k = stagger(window(a, 0.0f, 0.7f), i, 4, 0.6f);
        if (k <= 0.0f) continue;
        float h = far_[i].h * easeOutBack(k);
        paperShadow(4, -3, 0.18f);
        tri(far_[i].x - far_[i].w / 2, base, far_[i].x + far_[i].w / 2, base,
            far_[i].x, base + h, Col(0.66f, 0.78f, 0.88f));
        noShadow();
        // snowy paper cap + facet
        float cap = 0.22f;
        tri(far_[i].x - far_[i].w * cap / 2, base + h * (1 - cap), far_[i].x + far_[i].w * cap / 2,
            base + h * (1 - cap), far_[i].x, base + h, Col(0.96f, 0.98f, 1.0f));
        tri(far_[i].x, base, far_[i].x + far_[i].w / 2, base, far_[i].x, base + h,
            Col(0.58f, 0.70f, 0.82f, 0.55f));
    }
    for (int i = 0; i < 4; i++)
    {
        float k = stagger(window(a, 0.25f, 1.0f), i, 4, 0.6f);
        if (k <= 0.0f) continue;
        float h = mid_[i].h * easeOutBack(k);
        paperShadow(4, -3, 0.2f);
        tri(mid_[i].x - mid_[i].w / 2, base - 6, mid_[i].x + mid_[i].w / 2, base - 6,
            mid_[i].x, base - 6 + h, Col(0.50f, 0.72f, 0.60f));
        noShadow();
        tri(mid_[i].x, base - 6, mid_[i].x + mid_[i].w / 2, base - 6, mid_[i].x, base - 6 + h,
            Col(0.40f, 0.62f, 0.52f, 0.55f));
    }
}

void drawHills(float a)
{
    if (a <= 0.0f) return;
    float k1 = stage(a, 0.0f, 0.8f), k2 = stage(a, 0.25f, 1.0f);
    static std::vector<float> c1 = makeCrest(layout::HORIZON + 18, 14, 0.011f, 0.6f, 7, 0.027f, 2.0f);
    static std::vector<float> c2 = makeCrest(layout::HORIZON - 2, 11, 0.014f, 2.4f, 6, 0.033f, 0.3f);
    if (k1 > 0.0f)
    {
        riseBegin(layout::HORIZON - 30, k1);
        terrain(c1, layout::L, 8.0f, layout::HORIZON - 30, Col(0.58f, 0.80f, 0.50f), Col(0.70f, 0.87f, 0.55f), 0.22f);
        riseEnd();
    }
    if (k2 > 0.0f)
    {
        riseBegin(layout::HORIZON - 40, k2);
        terrain(c2, layout::L, 8.0f, layout::HORIZON - 40, Col(0.50f, 0.75f, 0.42f), Col(0.60f, 0.82f, 0.46f), 0.25f);
        riseEnd();
    }
}

// A pine tier: a triangle whose lower edge is cut into paper "teeth".
static void pineTier(float x, float base, float halfW, float top, float sway,
                     const Col& c, float s)
{
    const int TEETH = 6;
    float p[2 * (TEETH * 2 + 4)];
    int k = 0;
    p[k++] = x + sway;            p[k++] = base + top * s;                 // apex
    p[k++] = x + halfW * s;       p[k++] = base;                           // right corner
    for (int i = TEETH - 1; i >= 0; i--)                                   // teeth, right to left
    {
        float u = (i + 0.5f) / TEETH;
        p[k++] = x + halfW * s * (2.0f * u - 1.0f) + halfW * s / TEETH * 0.0f;
        p[k++] = base + 5.0f * s;                                          // notch
        float v = (float)i / TEETH;
        p[k++] = x + halfW * s * (2.0f * v - 1.0f);
        p[k++] = base - 0.5f * s;                                          // tooth tip
    }
    p[k++] = x - halfW * s;       p[k++] = base;
    poly(p, k / 2, c);
}

void paperPine(float x, float baseY, float s, float lightness)
{
    float t = now();
    Col trunk = hazeMix(Col(0.42f, 0.26f, 0.14f), lightness);
    Col trunkD = hazeMix(Col(0.32f, 0.19f, 0.10f), lightness);
    Col g1 = hazeMix(Col(0.16f, 0.45f, 0.31f), lightness);
    Col g2 = hazeMix(Col(0.22f, 0.54f, 0.35f), lightness);
    Col g3 = hazeMix(Col(0.31f, 0.65f, 0.41f), lightness);
    Col g4 = hazeMix(Col(0.42f, 0.75f, 0.46f), lightness);
    // each tier sways a little more the higher it sits
    float w = std::sin(t * 1.2f + x * 0.04f);
    struct Tier { float base, halfW, top; const Col* c; };
    Tier tiers[4] = { { 20, 47, 72, &g1 }, { 52, 41, 68, &g2 }, { 84, 34, 62, &g3 }, { 114, 26, 48, &g4 } };

    paperShadow(3 * s, -3 * s, 0.22f);
    rect(x - 7 * s, baseY, x + 7 * s, baseY + 38 * s, trunk);
    for (int i = 0; i < 4; i++)
    {
        float sw = w * (0.6f + 0.5f * i) * s;
        pineTier(x, baseY + tiers[i].base * s, tiers[i].halfW, tiers[i].top, sw, *tiers[i].c, s);
    }
    noShadow();
    // trunk shade, then facets: lit right half and shaded left half of every tier
    rect(x + 1 * s, baseY, x + 7 * s, baseY + 38 * s, Col(trunkD.r, trunkD.g, trunkD.b, 0.55f));
    for (int i = 0; i < 4; i++)
    {
        float sw = w * (0.6f + 0.5f * i) * s;
        float bx = baseY + tiers[i].base * s;
        float hw = tiers[i].halfW * s;
        tri(x + sw, bx + tiers[i].top * s, x + hw, bx, x + sw, bx, Col(1, 1, 1, 0.11f));
        tri(x + sw, bx + tiers[i].top * s, x - hw, bx, x + sw, bx, Col(0, 0.05f, 0.1f, 0.08f));
        // soft shade where the tier above overlaps
        if (i < 3) rect(x - hw * 0.55f, bx + (tiers[i].top - 8) * s, x + hw * 0.55f, bx + tiers[i].top * s * 0.80f, Col(0, 0.06f, 0.05f, 0.07f));
    }
}

void paperOak(float x, float baseY, float s, float lightness)
{
    float t = now();
    Col trunk = hazeMix(Col(0.45f, 0.28f, 0.15f), lightness);
    Col trunkD = hazeMix(Col(0.33f, 0.20f, 0.10f), lightness);
    Col g0 = hazeMix(Col(0.22f, 0.52f, 0.30f), lightness);
    Col g1 = hazeMix(Col(0.30f, 0.62f, 0.34f), lightness);
    Col g2 = hazeMix(Col(0.42f, 0.74f, 0.38f), lightness);
    Col g3 = hazeMix(Col(0.58f, 0.82f, 0.42f), lightness);
    float w1 = std::sin(t * 1.3f + x * 0.05f) * 1.6f * s;
    float w2 = std::sin(t * 1.7f + x * 0.05f + 1.0f) * 1.2f * s;

    paperShadow(3 * s, -3 * s, 0.22f);
    // trunk with root flare and two branches
    float tp[] = { x - 12 * s, baseY, x + 12 * s, baseY, x + 6 * s, baseY + 30 * s, x + 6 * s, baseY + 68 * s,
                   x - 6 * s, baseY + 68 * s, x - 6 * s, baseY + 30 * s };
    poly(tp, 6, trunk);
    float br[] = { x, baseY + 40 * s, x + 28 * s, baseY + 64 * s };
    ribbonTaper(br, 2, 7 * s, 3.5f * s, trunk);
    float bl[] = { x, baseY + 48 * s, x - 26 * s, baseY + 68 * s };
    ribbonTaper(bl, 2, 6 * s, 3.0f * s, trunk);
    // back layer (darkest) of the canopy
    circle(x - 40 * s + w1 * 0.5f, baseY + 78 * s, 26 * s, g0);
    circle(x + 40 * s + w1 * 0.5f, baseY + 80 * s, 27 * s, g0);
    circle(x - 30 * s + w1, baseY + 82 * s, 34 * s, g1);
    circle(x + 30 * s + w1, baseY + 82 * s, 34 * s, g1);
    circle(x + w2, baseY + 104 * s, 44 * s, g2);
    noShadow();
    rect(x + 1 * s, baseY, x + 12 * s, baseY + 30 * s, Col(trunkD.r, trunkD.g, trunkD.b, 0.5f));
    // shade under the canopy on the trunk
    ellipse(x, baseY + 66 * s, 22 * s, 5 * s, Col(0, 0.05f, 0.02f, 0.18f));
    // lit upper clumps and leaf-cluster dots
    circle(x - 10 * s + w2, baseY + 116 * s, 28 * s, g3);
    circle(x + 24 * s + w2, baseY + 104 * s, 18 * s, g3);
    circle(x - 34 * s + w1, baseY + 92 * s, 12 * s, g2);
    circle(x + 4 * s + w2, baseY + 134 * s, 12 * s, mix(g3, Col(1, 1, 0.8f), 0.2f));
    for (int i = 0; i < 7; i++)
    {
        float ang = i * 0.9f + 0.4f;
        float r = 20.0f + 13.0f * std::sin(i * 2.1f);
        circle(x + std::cos(ang) * r * s + w2, baseY + (100 + std::sin(ang) * 18.0f) * s, 2.2f * s, Col(1, 1, 0.85f, 0.16f));
    }
}

void drawDistantTrees(float a)
{
    if (a <= 0.0f) return;
    static const float xs[] = { 90, 125, 160, 215, 300, 345, 380, 430, 470, 545, 575, 640, 690, 730, 770, 880, 915 };
    int n = (int)(sizeof(xs) / sizeof(xs[0]));
    for (int i = 0; i < n; i++)
    {
        float k = stagger(a, i, n, 0.7f);
        if (k <= 0.0f) continue;
        float s = 0.30f + 0.10f * std::sin(i * 1.7f);
        float y = layout::HORIZON + 3 + 10 * std::sin(xs[i] * 0.02f + 1.2f);
        glPushMatrix();
        glTranslatef(xs[i], y, 0);
        glScalef(1, easeOutBack(k), 1);
        paperPine(0, 0, s, 0.45f);
        glPopMatrix();
    }
}

// ------------------------------------------------------------
// ground
// ------------------------------------------------------------
void drawGround(float a)
{
    if (a <= 0.0f) return;
    static std::vector<float> c = makeCrest(layout::HORIZON - 12, 6, 0.010f, 1.0f, 3, 0.031f, 4.0f);
    float k = stage(a, 0.0f, 1.0f);
    riseBegin(layout::B, 0.35f + 0.65f * k);
    terrain(c, layout::L, 8.0f, layout::B, Col(0.34f, 0.64f, 0.34f), Col(0.58f, 0.80f, 0.42f), 0.25f);
    riseEnd();
    // front paper edge of the page-ground
    rectGrad(layout::L, layout::B, layout::R, layout::B + 9, Col(0.20f, 0.42f, 0.24f), Col(0.28f, 0.54f, 0.30f));
    // a darker paper layer in front, with its own wavy edge, for depth
    static std::vector<float> c2 = makeCrest(layout::B + 20, 5, 0.017f, 0.6f, 3, 0.043f, 2.0f);
    riseBegin(layout::B, 0.35f + 0.65f * k);
    terrain(c2, layout::L, 8.0f, layout::B, Col(0.16f, 0.36f, 0.20f, 0.55f), Col(0.22f, 0.48f, 0.26f, 0.30f), 0.18f);
    riseEnd();
}

void drawGrassTufts(float a)
{
    if (a <= 0.0f) return;
    float t = now();
    for (size_t i = 0; i < g_tufts.size(); i++)
    {
        float k = stagger(a, (int)i, (int)g_tufts.size(), 0.7f);
        if (k <= 0.0f) continue;
        const Tuft& u = g_tufts[i];
        // wind: a slow gust travelling left to right plus a small personal flutter
        float gust = std::sin(t * 1.1f - u.x * 0.012f);
        float sway = (gust * 2.6f + std::sin(t * 2.3f + u.x * 0.05f) * 1.0f) * u.s;
        float seed = std::sin(u.x * 12.9898f + u.y * 78.233f) * 43758.5453f;
        seed -= std::floor(seed);                       // 0..1, fixed per tuft
        int blades = 3 + (int)(seed * 3.0f);            // 3..5 blades
        Col dark(0.19f, 0.45f, 0.24f, 0.92f), mid(0.24f, 0.54f, 0.28f, 0.92f), lite(0.33f, 0.64f, 0.34f, 0.92f);
        ellipse(u.x + 1.0f, u.y - 0.5f, 7.0f * u.s, 1.8f * u.s, Col(0.12f, 0.25f, 0.10f, 0.18f * k));
        for (int b = 0; b < blades; b++)
        {
            float f = (blades == 1) ? 0.0f : (2.0f * b / (blades - 1) - 1.0f);        // -1..1
            float hh = (8.0f + 6.0f * (1.0f - std::fabs(f)) + 4.0f * std::fabs(std::sin(seed * 40.0f + b * 1.9f))) * u.s * k;
            float bx = u.x + f * 4.2f * u.s;
            Col c = (b % 3 == 0) ? dark : (b % 3 == 1 ? mid : lite);
            tri(bx - 1.5f * u.s, u.y, bx + 1.5f * u.s, u.y,
                bx + f * 3.0f * u.s + sway * (0.5f + hh / (14.0f * u.s)), u.y + hh, c);
        }
    }
}
} // namespace env
