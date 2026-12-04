#include <GL/freeglut.h>
#include <cmath>
#include <vector>

#include "chapters/chapter3/castle_environment.h"
#include "chapters/chapter3/castle_effects.h"
#include "chapters/chapter3/castle_layout.h"
#include "chapters/chapter3/castle_state.h"
#include "shared/audio.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle;

namespace castle_env
{
static float g_t = 0.0f, g_wind = 0.0f;
static float g_pineShake[10], g_flower[40], g_tuft[24], g_cloudVel[4], g_cloudExtra[4];
static const float XL = -320.0f, XR = 1320.0f;      // draw wide so the camera can pull back

static void dec(float& v, float dt, float rate) { if (v > 0) { v -= dt * rate; if (v < 0) v = 0; } }

void init()
{
    g_t = g_wind = 0;
    for (int i = 0; i < 10; i++) g_pineShake[i] = 0;
    for (int i = 0; i < 40; i++) g_flower[i] = 0;
    for (int i = 0; i < 24; i++) g_tuft[i] = 0;
    for (int i = 0; i < 4; i++) { g_cloudVel[i] = 0; g_cloudExtra[i] = 0; }
}


void update(float dt)
{
    g_t += dt; g_wind += dt;
    for (int i = 0; i < 10; i++) dec(g_pineShake[i], dt, 0.8f);
    for (int i = 0; i < 40; i++) dec(g_flower[i], dt, 1.1f);
    for (int i = 0; i < 24; i++) dec(g_tuft[i], dt, 1.4f);
    for (int i = 0; i < 4; i++) { g_cloudExtra[i] += g_cloudVel[i] * dt; g_cloudVel[i] *= std::exp(-1.3f * dt); }
}

// pop-up that keeps absolute drawing coordinates (scales about the base point)
static bool popAbs(float x, float base, float amt)
{
    if (!beginPopUp(x, base, amt, 0)) return false;
    glTranslatef(-x, -base, 0);
    return true;
}

static float lightK() { return clamp01(st().light + 0.6f * st().awaken); }

// ------------------------------------------------------------
// sky, moon, clouds
// ------------------------------------------------------------
void drawSky()
{
    float k = lightK();
    float a = stage(st().unfold, 0.0f, 0.10f);
    Col horizon = mix(Col(0.80f, 0.62f, 0.90f), Col(1.0f, 0.80f, 0.76f), k);
    Col mid     = mix(Col(0.42f, 0.34f, 0.72f), Col(0.62f, 0.52f, 0.88f), k);
    Col top     = mix(Col(0.14f, 0.12f, 0.40f), Col(0.30f, 0.30f, 0.66f), k);
    rectGrad(XL, -100, XR, 330, withA(horizon, a), withA(mid, a));
    rectGrad(XL, 330, XR, 520, withA(mid, a), withA(top, a));
    rectGrad(XL, 520, XR, 900, withA(top, a), withA(shade(top, 0.8f), a));
}

void drawMoonAndClouds()
{
    float a = stage(st().unfold, 0.02f, 0.12f);
    if (a <= 0.01f) return;
    float pulse = castle_fx::moonPulse();
    float mx = 170, my = 520 + std::sin(g_t * 0.4f) * 3.0f;
    glow(mx, my, 120 + 40 * pulse + 6 * std::sin(g_t * 1.3f), Col(1.0f, 0.95f, 0.75f, (0.28f + 0.3f * pulse) * a));
    circle(mx, my, 36, Col(1.0f, 0.97f, 0.82f, a));
    circle(mx - 11, my + 9, 6, Col(0.90f, 0.86f, 0.70f, a)); circle(mx + 12, my - 8, 8, Col(0.92f, 0.88f, 0.72f, a));
    circle(mx + 5, my + 15, 4, Col(0.90f, 0.86f, 0.70f, a));
    // clouds
    struct C { float y, s, sp, off; };
    static const C cl[4] = { { 530, 1.0f, 6.0f, 0.10f }, { 575, 0.75f, 4.0f, 0.42f }, { 490, 0.9f, 5.0f, 0.68f }, { 555, 1.1f, 3.0f, 0.90f } };
    float span = (XR - XL) + 200.0f;
    for (int i = 0; i < 4; i++)
    {
        float x = XL - 100 + std::fmod(g_t * cl[i].sp + cl[i].off * span + g_cloudExtra[i], span);
        float s = cl[i].s, y = cl[i].y + std::sin(g_t * 0.3f + i * 1.7f) * 3;
        Col c = mix(Col(0.78f, 0.70f, 0.95f), Col(1.0f, 0.90f, 0.92f), lightK());
        c.a = 0.9f * a;
        ellipse(x, y, 46 * s, 14 * s, c);
        circle(x - 20 * s, y + 8 * s, 18 * s, c); circle(x + 8 * s, y + 13 * s, 22 * s, c); circle(x + 28 * s, y + 6 * s, 15 * s, c);
        ellipse(x, y - 6 * s, 40 * s, 6 * s, Col(0.60f, 0.50f, 0.80f, 0.35f * a));
    }
}

// ------------------------------------------------------------
// mountains
// ------------------------------------------------------------
static void range(float base, float seed, float spacing, float hMin, float hMax, const Col& c, const Col& snow, float snowFrac)
{
    rect(XL, base - 260, XR, base + 2, c);
    for (float x = XL + 20; x < XR; x += spacing)
    {
        float r1 = std::sin(x * 0.013f + seed) * 0.5f + 0.5f, r2 = std::sin(x * 0.031f + seed * 2.3f) * 0.5f + 0.5f;
        float h = lerp(hMin, hMax, r1), w = spacing * (0.85f + 0.5f * r2), px = x + (r2 - 0.5f) * 30;
        tri(px - w, base, px + w, base, px, base + h, c);
        if (snowFrac > 0)
        {
            float sh = h * snowFrac, sw = w * snowFrac;
            tri(px - sw, base + h - sh, px + sw, base + h - sh, px, base + h, snow);
            tri(px - sw * 0.2f, base + h - sh, px + sw * 0.55f, base + h - sh * 1.15f, px + sw * 0.25f, base + h - sh * 0.6f, withA(snow, 0.8f));
        }
    }
}

void drawMountains()
{
    float k = lightK();
    float u = st().unfold;
    // distant hills first, then three layered ranges rising from the page
    struct L { float s, e, base, seed, sp, h0, h1, snow; Col col; };
    Col far_ = mix(Col(0.46f, 0.38f, 0.70f), Col(0.66f, 0.56f, 0.84f), k);
    Col mid_ = mix(Col(0.34f, 0.30f, 0.60f), Col(0.50f, 0.46f, 0.76f), k);
    Col near_ = mix(Col(0.22f, 0.30f, 0.46f), Col(0.34f, 0.48f, 0.60f), k);
    Col snow = mix(Col(0.86f, 0.82f, 0.98f), Col(1.0f, 0.95f, 0.96f), k);
    float a0 = stage(u, 0.08f, 0.20f), a1 = stage(u, 0.12f, 0.24f), a2 = stage(u, 0.16f, 0.28f);
    if (popAbs(500, 236, a0)) { range(236, 1.0f, 120, 150, 250, far_, snow, 0.28f); endPopUp(); }
    if (popAbs(500, 236, a1)) { range(236, 4.2f, 100, 95, 170, mid_, snow, 0.18f); endPopUp(); }
    if (popAbs(500, 236, a2)) { range(236, 7.7f, 90, 50, 105, near_, snow, 0.0f); endPopUp(); }
}

// ------------------------------------------------------------
// pines, bushes
// ------------------------------------------------------------
static void pine(float x, float base, float s, int id, float amount)
{
    if (!beginPopUp(x, base, amount, 0)) return;
    float k = lightK();
    float sk = g_pineShake[id % 10];
    float sw = std::sin(g_wind * 1.2f + x * 0.05f) * 2.0f + std::sin(g_t * 24.0f) * 6.0f * sk * sk;
    Col trunk(0.35f, 0.24f, 0.22f);
    Col g1 = mix(Col(0.16f, 0.40f, 0.40f), Col(0.28f, 0.58f, 0.50f), k), g2 = shade(g1, 1.15f), g3 = shade(g1, 0.82f);
    ellipse(0, 0, 22 * s, 4 * s, Col(0, 0, 0, 0.2f));
    rect(-5 * s, 0, 5 * s, 26 * s, trunk);
    paperShadow(2, -2, 0.22f);
    for (int i = 0; i < 4; i++)
    {
        float w = (50 - i * 10) * s, y0 = (14 + i * 30) * s, h = (46 - i * 4) * s;
        float off = sw * (0.4f + i * 0.35f) * s;
        tri(-w + off * 0.3f, y0, w + off * 0.3f, y0, off, y0 + h, i % 2 ? g2 : g1);
        tri(-w + off * 0.3f, y0, off, y0, off, y0 + h, g3);           // paper fold shade
    }
    noShadow();
    glPopMatrix();
}

struct PineDef { float x, base, s; };
static const PineDef PINES[] = { { 40, 244, 1.0f }, { 112, 238, 1.15f }, { 178, 242, 0.9f }, { 255, 246, 0.7f },
                                 { 745, 246, 0.7f }, { 822, 242, 0.95f }, { 892, 238, 1.15f }, { 962, 244, 1.0f },
                                 { -40, 240, 1.1f }, { 1040, 240, 1.1f } };

void drawForest()
{
    float u = st().unfold;
    for (int i = 0; i < 10; i++)
        pine(PINES[i].x, PINES[i].base, PINES[i].s, i, stagger(stage(u, 0.20f, 0.36f), i, 10, 0.6f));
    // bushes along the castle hill
    float k = lightK();
    Col b = mix(Col(0.20f, 0.46f, 0.40f), Col(0.32f, 0.60f, 0.46f), k);
    float am = stage(u, 0.26f, 0.38f);
    if (am > 0)
        for (int i = 0; i < 7; i++)
        {
            float x = 150 + i * 105 + (i % 2) * 20;
            if (x > 270 && x < 730) continue;                                // castle stands there
            float sw = std::sin(g_wind * 1.4f + i) * 1.5f;
            circle(x + sw, 240, 20 * am, b); circle(x + 18 + sw, 238, 15 * am, shade(b, 1.1f)); circle(x - 16 + sw, 238, 14 * am, shade(b, 0.9f));
        }
}

// ------------------------------------------------------------
// ground, moat, path
// ------------------------------------------------------------
static float pathY(float x) { return 130.0f + 14.0f * std::sin(x * 0.012f) + 6.0f * std::sin(x * 0.03f + 1); }

void drawGround()
{
    float k = lightK();
    float u = st().unfold;
    float a = stage(u, 0.84f, 0.96f);
    // castle hill (behind the moat)
    Col hill = mix(Col(0.22f, 0.46f, 0.42f), Col(0.34f, 0.62f, 0.48f), k);
    rect(XL, -100, XR, 238, hill);
    if (a <= 0.001f) return;
    if (!popAbs(500, 100, a)) return;
    // moat
    Col w1 = mix(Col(0.26f, 0.38f, 0.74f), Col(0.38f, 0.58f, 0.88f), k), w2 = mix(Col(0.42f, 0.56f, 0.88f), Col(0.60f, 0.80f, 0.96f), k);
    rectGrad(XL, MOAT_Y1, XR, MOAT_Y2, w1, w2);
    for (int i = 0; i < 26; i++)
    {
        float y = MOAT_Y1 + 6 + (i % 5) * 12.0f;
        float x = XL + std::fmod(i * 97.0f + g_t * (12.0f + (i % 3) * 5.0f), XR - XL);
        float len = 26 + (i % 4) * 8;
        line(x, y, x + len, y + std::sin(g_t * 2 + i) * 1.5f, 2.0f, Col(1, 1, 1, 0.22f));
    }
    // reflections of the lit windows
    float aw = st().awaken;
    if (aw > 0.01f)
        for (int i = 0; i < WINDOW_COUNT; i++)
        {
            float x, y, w, h; windowPos(i, x, y, w, h);
            float lit = clamp01(aw * 2.0f - i * 0.05f);
            line(x, MOAT_Y2 - 6, x + std::sin(g_t * 2 + i) * 3, MOAT_Y1 + 8, 3.0f, Col(1.0f, 0.88f, 0.5f, 0.35f * lit));
        }
    // stone lip of the castle foundation + near bank
    rect(XL, MOAT_Y2 - 2, XR, MOAT_Y2 + 4, Col(0.50f, 0.46f, 0.56f));
    Col grass = mix(Col(0.24f, 0.50f, 0.40f), Col(0.36f, 0.64f, 0.46f), k);
    rect(XL, -100, XR, BANK_Y, grass);
    for (float x = XL; x < XR; x += 24)
        circle(x, BANK_Y - 1 + std::sin(x * 0.1f) * 2, 13, grass);
    rectGrad(XL, B - 20, XR, 150, shade(grass, 0.85f), withA(grass, 0.0f));
    // winding path from the left, ending at the drawbridge
    float pts[16];
    int n = 7;
    float xs[7] = { -120, 30, 170, 300, 400, 470, 500 };
    float ys[7] = { pathY(-120) - 10, pathY(30), pathY(170) - 8, pathY(300) + 6, pathY(400), 150, 168 };
    for (int i = 0; i < n; i++) { pts[i * 2] = xs[i]; pts[i * 2 + 1] = ys[i]; }
    Col pc = mix(Col(0.68f, 0.56f, 0.48f), Col(0.86f, 0.74f, 0.58f), k);
    ribbonTaper(pts, n, 46, 30, shade(pc, 0.82f));
    ribbonTaper(pts, n, 40, 26, pc);
    for (int i = 0; i < 16; i++)
    {
        float t = i / 15.0f, x = lerp(-80, 495, t);
        float y = pathY(x) + (x > 380 ? lerp(0, 36, clamp01((x - 380) / 120)) : 0);
        ellipse(x + std::sin(i * 3.1f) * 5, y + std::cos(i * 2.3f) * 5, 5, 3, shade(pc, 0.85f));
    }
    endPopUp();
}

// ------------------------------------------------------------
// foreground: rocks (hiding the chest), flowers, grass, front pines
// ------------------------------------------------------------
static void rockShape(float x, float y, float s, float rot, const Col& c)
{
    glPushMatrix(); glTranslatef(x, y, 0); glRotatef(rot, 0, 0, 1); glScalef(s, s, 1);
    paperShadow(2, -2, 0.25f);
    float p[] = { -26, 0, -22, 16, -6, 26, 14, 22, 28, 8, 24, -2 };
    poly(p, 6, c);
    noShadow();
    poly(p, 6, withA(Col(1, 1, 1), 0.0f));
    tri(-6, 26, 14, 22, 2, 8, shade(c, 1.15f));
    glPopMatrix();
}

void drawRocks()
{
    float u = st().unfold;
    float a = stage(u, 0.86f, 0.98f);
    if (a <= 0.001f) return;
    float k = lightK();
    Col rock = mix(Col(0.42f, 0.40f, 0.52f), Col(0.58f, 0.56f, 0.66f), k);
    // the cover rocks slide apart when Tock notices the chest
    rockShape(800, 128, 1.25f * a, -6, rock);
    rockShape(870, 124, 1.1f * a, 8, shade(rock, 0.92f));
    rockShape(836, 116, 0.95f * a, 2, shade(rock, 1.08f));
    // a few more rocks around the scene
    rockShape(120, 112, 0.8f * a, 5, rock); rockShape(260, 104, 0.55f * a, -8, shade(rock, 0.9f));
    rockShape(700, 108, 0.65f * a, 12, shade(rock, 1.05f)); rockShape(920, 118, 0.7f * a, -4, rock);
}

void drawForeground()
{
    float k = lightK();
    float u = st().unfold;
    float a = stage(u, 0.86f, 0.98f);
    if (a <= 0.001f) return;
    // grass tufts
    Col gr = mix(Col(0.16f, 0.42f, 0.34f), Col(0.26f, 0.58f, 0.42f), k);
    for (int i = 0; i < 24; i++)
    {
        float x = 70 + i * 36.5f + (i % 3) * 8, y = B + 4 + (i * 17) % 40;
        float tw = g_tuft[i];
        float sw = std::sin(g_wind * 1.2f + i) * 2.0f + std::sin(g_t * 20.0f + i) * 5.0f * tw * tw;
        for (int b = -1; b <= 1; b++)
        {
            float tx[] = { x + b * 4, y, x + b * 7 + sw + b * 3, y + 14 * a, x + b * 9 + sw * 1.4f, y + 20 * a };
            ribbonTaper(tx, 3, 3.0f, 0.5f, b == 0 ? shade(gr, 1.2f) : gr);
        }
    }
    // flowers: lavender, pink, gold, cyan (night garden)
    static const Col fc[5] = { Col(0.85f, 0.62f, 1.0f), Col(1.0f, 0.55f, 0.75f), Col(1.0f, 0.85f, 0.35f), Col(0.50f, 0.88f, 1.0f), Col(1.0f, 0.95f, 0.90f) };
    for (int i = 0; i < 40; i++)
    {
        float x = 70 + i * 21.5f + (i % 4) * 5, y = B + 8 + ((i * 37) % 36);
        if (x > 780 && x < 900 && y > 120) continue;                       // keep the chest area clear
        float wg = g_flower[i];
        float sw = std::sin(g_wind * 1.5f + i * 0.9f) * 2.5f + std::sin(g_t * 22.0f + i) * 7.0f * wg * wg;
        float bl = st().transform;
        float hx = x + sw, hy = y + 20 * a + std::sin(wg * PI) * 5.0f + 16.0f * bl;
        line(x, y, hx, hy - 3, 1.6f, Col(0.25f, 0.55f, 0.35f));
        for (int p = 0; p < 5; p++)
        {
            float an = p * 1.2566f + g_t * 0.2f * (wg > 0 ? 6.0f : 1.0f);
            circle(hx + std::cos(an) * 4.5f * a * (1 + bl), hy + std::sin(an) * 4.5f * a * (1 + bl), 3.2f * a * (1 + 0.8f * bl), fc[i % 5]);
        }
        circle(hx, hy, 2.4f * a * (1 + 0.6f * bl), Col(1.0f, 0.88f, 0.4f));
        if (bl > 0.1f) glow(hx, hy, 12 + 10 * bl, withA(fc[i % 5], 0.3f * bl));
        if (a > 0.9f && wg > 0.2f) glow(hx, hy, 14, withA(fc[i % 5], 0.35f * wg));
    }
}

void drawTerrace()
{
    float k = lightK();
    // distant rooftops and spires of the castle, lit from within
    for (int i = 0; i < 9; i++)
    {
        float x = -60 + i * 130 + (i % 2) * 28, w = 34 + (i * 13) % 22, h = 110 + (i * 47) % 90;
        Col wall = mix(Col(0.20f, 0.16f, 0.36f), Col(0.34f, 0.28f, 0.52f), k);
        rect(x - w, 150, x + w, 150 + h, wall);
        tri(x - w - 8, 150 + h, x + w + 8, 150 + h, x, 150 + h + 80, shade(wall, 1.25f));
        for (int j = 0; j < 3; j++)
            rect(x - 5, 180 + j * 34, x + 5, 196 + j * 34, Col(1.0f, 0.86f, 0.45f, 0.5f + 0.4f * std::sin(g_t * 1.5f + i + j)));
    }
    // stone terrace floor
    Col st1 = mix(Col(0.46f, 0.42f, 0.56f), Col(0.66f, 0.60f, 0.72f), k);
    rectGrad(XL, -100, XR, 205, shade(st1, 0.8f), st1);
    for (int r = 0; r < 4; r++)
        for (float x = XL + (r % 2) * 45; x < XR; x += 90)
            line(x, 100 + r * 26, x + 90, 100 + r * 26, 1.4f, withA(shade(st1, 0.6f), 0.5f)),
            line(x, 100 + r * 26, x, 126 + r * 26, 1.4f, withA(shade(st1, 0.6f), 0.5f));
    // parapet wall with merlons
    rectGrad(XL, 205, XR, 262, shade(st1, 1.05f), shade(st1, 0.85f));
    for (float x = XL; x < XR; x += 52) rect(x + 6, 262, x + 38, 286, shade(st1, 0.95f));
    for (float x = XL; x < XR; x += 52) line(x, 205, x, 262, 1.4f, withA(shade(st1, 0.6f), 0.5f));
    rect(XL, 200, XR, 208, shade(st1, 0.7f));
    // two torches
    for (int i = 0; i < 2; i++)
    {
        float tx = i ? 120 : 880;
        rect(tx - 3, 230, tx + 3, 300, Col(0.35f, 0.25f, 0.2f));
        float fl = std::sin(g_t * 11 + i) * 2;
        glow(tx, 316, 50, Col(1.0f, 0.7f, 0.3f, 0.35f));
        ellipse(tx + fl * 0.4f, 312, 7, 12 + fl, Col(1.0f, 0.6f, 0.2f)); ellipse(tx, 311, 3.5f, 7, Col(1.0f, 0.9f, 0.5f));
    }
}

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

// ------------------------------------------------------------
// hover + click reactions
// ------------------------------------------------------------
static const char* probe(float mx, float my, bool react)
{
    fx::ParticleSystem& ps = castle_fx::particles();
    // moon
    if (std::hypot(mx - 170, my - 520) < 46)
    {
        if (react) { castle_fx::pulseMoon(); castle_fx::sparkleBurst(170, 520, 22, true); audio::play(audio::SFX_SPARKLE); }
        return "Moon";
    }
    // clouds (positions as drawn)
    struct C { float y, s, sp, off; };
    static const C cl[4] = { { 530, 1.0f, 6.0f, 0.10f }, { 575, 0.75f, 4.0f, 0.42f }, { 490, 0.9f, 5.0f, 0.68f }, { 555, 1.1f, 3.0f, 0.90f } };
    float span = (XR - XL) + 200.0f;
    for (int i = 0; i < 4; i++)
    {
        float x = XL - 100 + std::fmod(g_t * cl[i].sp + cl[i].off * span + g_cloudExtra[i], span);
        float y = cl[i].y + std::sin(g_t * 0.3f + i * 1.7f) * 3;
        if (inEllipse(mx, my, x + 4, y + 8, 56 * cl[i].s, 26 * cl[i].s))
        {
            if (react) { g_cloudVel[i] = 150.0f; ps.mist(x, y, 6); audio::play(audio::SFX_FLUTTER); }
            return "Cloud";
        }
    }
    // pines
    for (int i = 0; i < 8; i++)
    {
        const PineDef& p = PINES[i];
        if (inEllipse(mx, my, p.x, p.base + 70 * p.s, 46 * p.s, 76 * p.s))
        {
            if (react)
            {
                g_pineShake[i] = 1.0f;
                for (int q = 0; q < 6; q++) ps.leaf(p.x + rnd(-30, 30) * p.s, p.base + (60 + rnd(0, 70)) * p.s, p.base - 4);
                audio::play(audio::SFX_TREE);
            }
            return "Pine tree";
        }
    }
    // flowers and grass in the foreground
    if (my < 160 && my > B)
    {
        bool hit = false;
        for (int i = 0; i < 40; i++)
        {
            float x = 70 + i * 21.5f + (i % 4) * 5, y = B + 8 + ((i * 37) % 36) + 20;
            if (x > 780 && x < 900 && y > 140) continue;
            if (std::hypot(mx - x, my - y) < 16) hit = true;
        }
        if (hit)
        {
            if (react)
            {
                for (int i = 0; i < 40; i++)
                {
                    float x = 70 + i * 21.5f + (i % 4) * 5, y = B + 28 + ((i * 37) % 36);
                    float d = std::hypot(mx - x, my - y);
                    if (d < 80) g_flower[i] = std::max(g_flower[i], 1.0f - d / 80.0f);
                }
                ps.sparkles(mx, my, 10, Col(1.0f, 0.75f, 0.95f), 70, 5);
                audio::play(audio::SFX_BLOOM);
            }
            return "Flowers";
        }
    }
    // moat water
    if (my > MOAT_Y1 + 4 && my < MOAT_Y2 - 4)
    {
        bool bridgeHere = std::fabs(mx - CX) < 55;
        if (!bridgeHere)
        {
            if (react) { castle_fx::ripple(mx, my); ps.drops(mx, my, 8); audio::play(audio::SFX_SPLASH); }
            return "Moat";
        }
    }
    // twinkling sky: a click far from everything sends a shooting star
    if (my > 440 && my < T)
    {
        if (react) { castle_fx::shootingStar(); castle_fx::sparkleBurst(mx, my, 10, true); }
        return "Stars";
    }
    return 0;
}

const char* hover(float x, float y) { return probe(x, y, false); }
bool poke(float x, float y) { return probe(x, y, true) != 0; }
}
