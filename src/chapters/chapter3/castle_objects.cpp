#include <GL/freeglut.h>
#include <cmath>

#include "chapters/chapter3/castle_objects.h"
#include "chapters/chapter3/castle_effects.h"
#include "chapters/chapter3/castle_layout.h"
#include "chapters/chapter3/castle_state.h"
#include "shared/audio.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle;

namespace castle_obj
{
static float g_t = 0.0f, g_flutter = 0.0f, g_bridgeShake = 0.0f;
static float g_flagWave[FLAG_COUNT];
static float g_towerAnim = -1.0f, g_towerDone = 0.0f;       // castle tower that moves
static float g_bellAng = 0.0f, g_bellVel = 0.0f, g_bellGlow = 0.0f;
static float g_eyes[WINDOW_COUNT];
static float g_bird = -1.0f;                                  // tiny bird popping out of the tower

void init()
{
    g_t = 0; g_flutter = g_bridgeShake = 0; for (int i = 0; i < FLAG_COUNT; i++) g_flagWave[i] = 0;
    g_towerAnim = -1; g_towerDone = 0; g_bellAng = g_bellVel = g_bellGlow = 0; g_bird = -1;
    for (int i = 0; i < WINDOW_COUNT; i++) g_eyes[i] = 0;
}
void update(float dt)
{
    g_t += dt;
    g_flutter -= dt * 0.8f; if (g_flutter < 0) g_flutter = 0;
    g_bridgeShake -= dt * 1.6f; if (g_bridgeShake < 0) g_bridgeShake = 0;
    if (g_towerAnim >= 0) { g_towerAnim += dt / 2.4f; if (g_towerAnim >= 1.0f) { g_towerAnim = -1; g_towerDone = 1; } }
    // bell: damped pendulum
    g_bellVel += -g_bellAng * 55.0f * dt; g_bellVel *= std::exp(-1.5f * dt); g_bellAng += g_bellVel * dt * 28.0f;
    g_bellGlow = std::max(0.0f, g_bellGlow - dt * 1.4f);
    for (int i = 0; i < WINDOW_COUNT; i++) if (g_eyes[i] > 0) g_eyes[i] = std::max(0.0f, g_eyes[i] - dt);
    if (g_bird >= 0) { g_bird += dt; if (g_bird > 2.4f) g_bird = -1; }
}
void flagFlutter(float a) { g_flutter = clampf(g_flutter + a, 0.0f, 2.0f); }
void bridgePoke() { g_bridgeShake = 1.0f; }
void moveTower() { if (g_towerAnim < 0) g_towerAnim = 0; }
void ringBell() { g_bellVel = 2.2f; g_bellGlow = 1.0f; }
void windowEyes(int i) { if (i >= 0 && i < WINDOW_COUNT) g_eyes[i] = 1.4f; }
void birdPop() { if (g_bird < 0) g_bird = 0; }
float bellSwing() { return g_bellAng; }

static bool popAbs(float x, float base, float amt)
{
    if (!beginPopUp(x, base, amt, 0)) return false;
    glTranslatef(-x, -base, 0);
    return true;
}
static float lightK() { return clamp01(st().light + 0.6f * st().awaken); }

// ---------- stone helpers ----------
static Col stone(float f = 1.0f)
{
    Col c = mix(Col(0.70f, 0.62f, 0.62f), Col(0.92f, 0.80f, 0.64f), lightK() * 0.8f + 0.1f);
    return shade(c, f);
}
static void bricks(float x1, float y1, float x2, float y2, const Col& c)
{
    Col d = withA(shade(c, 0.78f), 0.55f);
    int row = 0;
    for (float y = y1 + 12; y < y2 - 2; y += 12, row++)
    {
        line(x1, y, x2, y, 1.2f, d);
        for (float x = x1 + (row % 2 ? 9 : 20); x < x2 - 2; x += 22) line(x, y - 12, x, y, 1.2f, d);
    }
}
static void battlements(float x1, float x2, float y, const Col& c)
{
    int n = (int)((x2 - x1) / 16);
    if (n < 1) n = 1;
    float step = (x2 - x1) / n;
    for (int i = 0; i < n; i++)
    {
        float mx = x1 + i * step;
        rect(mx + 1, y, mx + step * 0.62f, y + 9, i % 2 ? shade(c, 0.92f) : c);
    }
}
static void cone(float cx, float baseY, float halfW, float h, const Col& c)
{
    ellipse(cx, baseY, halfW + 6, 5, shade(c, 0.7f));
    tri(cx - halfW, baseY, cx + halfW, baseY, cx, baseY + h, c);
    tri(cx + halfW * 0.05f, baseY, cx + halfW, baseY, cx, baseY + h, shade(c, 0.78f));     // shaded side
    tri(cx - halfW * 0.6f, baseY + h * 0.18f, cx - halfW * 0.15f, baseY + h * 0.18f, cx - halfW * 0.28f, baseY + h * 0.6f, withA(shade(c, 1.25f), 0.6f));
    for (int i = 1; i < 4; i++)
    {
        float t = i * 0.22f, w = halfW * (1 - t);
        line(cx - w, baseY + h * t, cx + w, baseY + h * t, 1.3f, withA(shade(c, 0.6f), 0.5f));
    }
    ellipse(cx, baseY + 1, halfW + 4, 4, withA(Col(0, 0, 0), 0.0f));
}

// ---------- windows ----------
static float winLit(int i)
{
    float aw = st().awaken;
    float awake = clamp01((aw - 0.65f * i / (WINDOW_COUNT - 1)) / 0.35f);
    float dim = 0.40f + 0.18f * std::sin(g_t * 1.3f + i * 1.9f);          // the castle's windows glow softly even before the magic
    return std::max(awake, dim);
}
static void window(int i, float a)
{
    float x, y, w, h; windowPos(i, x, y, w, h);
    float lit = winLit(i);
    Col dark(0.12f, 0.09f, 0.24f), warm(1.0f, 0.86f, 0.42f);
    Col c = mix(dark, warm, lit);
    float hw = w * 0.5f, hh = h * 0.5f;
    rect(x - hw - 2, y - hh - 2, x + hw + 2, y + hh + 2, withA(stone(0.7f), a));
    rect(x - hw, y - hh, x + hw, y + hh - hw, withA(c, a));
    dome(x, y + hh - hw, hw, hw + 2, withA(c, a));
    line(x, y - hh, x, y + hh, 1.2f, withA(stone(0.7f), a));
    line(x - hw, y, x + hw, y, 1.2f, withA(stone(0.7f), a));
    if (lit > 0.01f) glow(x, y, 20 + 10 * std::sin(g_t * 3 + i), Col(1.0f, 0.85f, 0.4f, 0.45f * lit * a));
    float ey = g_eyes[i];
    if (ey > 0)
    {
        float k = ey > 1.2f ? (1.4f - ey) / 0.2f : (ey < 0.25f ? ey / 0.25f : 1.0f);
        float lk = std::sin(g_t * 5.0f) * 1.2f;
        rect(x - hw, y - hh, x + hw, y + hh - hw, Col(0.05f, 0.03f, 0.10f, 0.9f * k));
        circle(x - hw * 0.45f, y + 2, hw * 0.42f + 1, Col(1.0f, 1.0f, 0.9f, k)); circle(x + hw * 0.45f, y + 2, hw * 0.42f + 1, Col(1.0f, 1.0f, 0.9f, k));
        circle(x - hw * 0.45f + lk, y + 2, hw * 0.2f, Col(0.1f, 0.05f, 0.15f, k)); circle(x + hw * 0.45f + lk, y + 2, hw * 0.2f, Col(0.1f, 0.05f, 0.15f, k));
    }
}

// ---------- parts ----------
static void tower(float cx, float w, float base, float top, float a)
{
    Col l = stone(1.12f), r = stone(0.72f);
    rectGradH(cx - w / 2, base, cx + w / 2, top, withA(l, a), withA(r, a));
    bricks(cx - w / 2, base, cx + w / 2, top, stone());
    rect(cx - w / 2 - 4, top - 2, cx + w / 2 + 4, top + 6, withA(stone(0.85f), a));
    battlements(cx - w / 2 - 4, cx + w / 2 + 4, top + 6, stone(1.0f));
    paperShadow(3, -2, 0.12f); noShadow();
}

static void flag(int i, float a)
{
    float fx, fy; flagPos(i, fx, fy);
    float aw = st().awaken;
    float amp = 3.0f + 5.0f * aw + 7.0f * g_flutter;
    float sp = 3.0f + 2.0f * aw;
    static const Col fc[FLAG_COUNT] = { Col(0.95f, 0.35f, 0.55f), Col(0.55f, 0.40f, 0.95f), Col(1.0f, 0.82f, 0.25f), Col(0.30f, 0.85f, 0.90f), Col(1.0f, 0.55f, 0.35f) };
    float poleTop = fy + 22;
    line(fx, fy - 6, fx, poleTop, 2.2f, withA(Col(0.38f, 0.28f, 0.22f), a));
    circle(fx, poleTop + 1, 2.5f, withA(Col(1.0f, 0.85f, 0.3f), a));
    float len = 34;
    float top[8], bot[8];
    for (int k = 0; k < 4; k++)
    {
        float t = k / 3.0f;
        float wv = std::sin(g_t * sp - t * 3.5f + i * 1.3f) * amp * t;
        top[k * 2] = fx + 2 + t * len;       top[k * 2 + 1] = poleTop - 2 + wv;
        bot[k * 2] = fx + 2 + t * len * 0.92f; bot[k * 2 + 1] = poleTop - 16 + wv * 1.1f - t * 4;
    }
    // swallow-tail flag as a strip of quads
    for (int k = 0; k < 3; k++)
    {
        Col c = withA(k % 2 ? shade(fc[i], 1.1f) : fc[i], a);
        float p[8] = { top[k * 2], top[k * 2 + 1], top[k * 2 + 2], top[k * 2 + 3], bot[k * 2 + 2], bot[k * 2 + 3], bot[k * 2], bot[k * 2 + 1] };
        poly(p, 4, c);
    }
    star(fx + 9, poleTop - 9 + std::sin(g_t * sp + i) * 1.0f, 3.5f, 1.5f, 5, 0, withA(Col(1, 1, 0.8f), a * 0.9f));
}

void drawCastle()
{
    float u = st().unfold;
    float aWall  = stage(u, 0.34f, 0.46f);
    float aKeep  = stage(u, 0.42f, 0.54f);
    float aFront = stage(u, 0.50f, 0.62f);
    float aBack  = stage(u, 0.58f, 0.70f);
    float aRoof  = stage(u, 0.66f, 0.78f);
    float aGate  = stage(u, 0.74f, 0.86f);
    float aw = st().awaken;

    // castle glow when awake
    if (aw > 0.01f) glow(CX, 330, 330, Col(1.0f, 0.82f, 0.45f, 0.20f * aw));

    // ---- far towers + side walls (stage: walls)
    if (popAbs(CX, WALL_Y, aWall))
    {
        float e = g_towerAnim >= 0 ? smooth(g_towerAnim) : g_towerDone;
        float pulse = g_towerAnim >= 0 ? std::sin(g_towerAnim * PI) : 0.0f;
        float tfm = 1.0f - st().transform;                  // the towers unfold and settle when the castle remembers
        for (int s = 0; s < 2; s++)
        {
            float tx = FAR_TOWER_X[s];
            float lean = 0, lift = 0, xo = 0;
            if (s == 0) lean = lerp(7.0f, -6.0f, e) + std::sin(g_t * 0.9f) * 0.8f + pulse * 5.0f;        // the tower that leans sideways
            else { lift = 12.0f + 26.0f * pulse + 8.0f * e + std::sin(g_t * 1.4f) * 3.0f; xo = 16.0f * pulse; }   // the tower that floats above the walls
            if (s == 1) // little stones drifting in the gap
                for (int q = 0; q < 4; q++) rect(tx - 30 + q * 20, WALL_Y + 4 + lift * 0.5f + std::sin(g_t * 2 + q) * 3, tx - 24 + q * 20, WALL_Y + 10 + lift * 0.5f + std::sin(g_t * 2 + q) * 3, stone(0.8f));
            lean *= tfm; lift *= tfm; xo *= tfm;
            glPushMatrix();
            glTranslatef(tx + xo, WALL_Y + lift, 0); glRotatef(lean, 0, 0, 1); glTranslatef(-tx, -WALL_Y, 0);
            tower(tx, 52, WALL_Y, 340, 1.0f);
            cone(tx, 346, 36, 66, s ? Col(0.30f, 0.62f, 0.66f) : Col(0.34f, 0.66f, 0.64f));
            window(s ? 13 : 12, 1.0f);
            flag(s ? 4 : 3, 1.0f);
            glPopMatrix();
        }
        // curtain walls
        float xs[2][2] = { { 258, 412 }, { 588, 742 } };
        for (int s = 0; s < 2; s++)
        {
            rectGrad(xs[s][0], WALL_Y, xs[s][1], 296, stone(0.80f), stone(1.05f));
            bricks(xs[s][0], WALL_Y, xs[s][1], 296, stone());
            rect(xs[s][0], 292, xs[s][1], 300, stone(0.88f));
            battlements(xs[s][0], xs[s][1], 300, stone(1.0f));
            // wall base shadow
            rect(xs[s][0], WALL_Y, xs[s][1], WALL_Y + 6, withA(Col(0.15f, 0.1f, 0.25f), 0.35f));
        }
        // stone arches decoration on the walls
        for (int s = 0; s < 2; s++)
            for (int j = 0; j < 4; j++)
            {
                float ax = (s ? 612 : 282) + j * 34;
                dome(ax + 8, 262, 9, 14, withA(Col(0.25f, 0.2f, 0.35f), 0.45f));
                rect(ax - 1, 248, ax + 17, 262, withA(Col(0.25f, 0.2f, 0.35f), 0.45f));
            }
        endPopUp();
    }
    // ---- back towers (behind the keep)
    if (popAbs(CX, 300, aBack))
    {
        for (int s = 0; s < 2; s++)
        {
            tower(BACK_TOWER_X[s], 44, 300, 440, 1.0f);
        }
        endPopUp();
    }
    // ---- keep (main building)
    if (popAbs(CX, WALL_Y, aKeep))
    {
        rectGradH(KEEP_X1, WALL_Y, KEEP_X2, KEEP_TOP, stone(1.05f), stone(0.78f));
        bricks(KEEP_X1, WALL_Y, KEEP_X2, KEEP_TOP, stone());
        // decorative band + pillars
        rect(KEEP_X1, 300, KEEP_X2, 308, stone(0.7f));
        for (int j = 0; j < 7; j++)
        {
            float px = KEEP_X1 + 12 + j * 26;
            line(px, 308, px, KEEP_TOP, 2.0f, withA(stone(0.7f), 0.6f));
        }
        rect(KEEP_X1 - 5, KEEP_TOP - 2, KEEP_X2 + 5, KEEP_TOP + 6, stone(0.86f));
        battlements(KEEP_X1 - 5, KEEP_X2 + 5, KEEP_TOP + 6, stone(1.0f));
        // central tower rising behind the roof line
        tower(CX, 58, KEEP_TOP, SPIRE_TOP, 1.0f);
        endPopUp();
    }
    // ---- front towers
    if (popAbs(CX, WALL_Y, aFront))
    {
        for (int s = 0; s < 2; s++) tower(FRONT_TOWER_X[s], FRONT_TOWER_W, WALL_Y, FRONT_TOWER_TOP, 1.0f);
        endPopUp();
    }
    // ---- roofs
    if (popAbs(CX, 420, aRoof))
    {
        for (int s = 0; s < 2; s++)
        {
            cone(BACK_TOWER_X[s], 446, 32, 54, s ? Col(0.90f, 0.40f, 0.60f) : Col(0.60f, 0.42f, 0.90f));
            cone(FRONT_TOWER_X[s], FRONT_TOWER_TOP + 10, 56, 84, s ? Col(0.62f, 0.40f, 0.92f) : Col(0.92f, 0.42f, 0.62f));
        }
        cone(CX, SPIRE_TOP + 8, 42, 76, Col(0.96f, 0.76f, 0.28f));
        endPopUp();
    }
    // ---- windows (drawn over the stone, light up one by one)
    float aWin = clamp01(aKeep * 0.5f + aFront * 0.5f);
    for (int i = 1; i < WINDOW_COUNT; i++)
    {
        if (i == 12 || i == 13) continue;                       // drawn with their (moving) towers
        float wa = (i < 3 || i == 5 || i == 14 || i == 15 || i == 12 || i == 13) ? aWall : aWin;
        if (i == 10 || i == 11) wa = aBack;
        if (wa > 0.7f) window(i, 1.0f);
    }
    // ---- flags
    if (aRoof > 0.7f)
        for (int i = 0; i < 3; i++) flag(i, 1.0f);

    // ---- gate arch + gate interior (the bridge covers it when raised)
    if (aGate > 0.001f && popAbs(CX, WALL_Y, aGate))
    {
        float ax1 = GATE_X1 - 12, ax2 = GATE_X2 + 12;
        rect(ax1, WALL_Y, ax2, GATE_TOP - 14, stone(0.7f));
        dome(CX, GATE_TOP - 14, (ax2 - ax1) / 2, 28, stone(0.7f));
        rect(GATE_X1, WALL_Y, GATE_X2, GATE_TOP - 14, Col(0.10f, 0.07f, 0.16f));
        dome(CX, GATE_TOP - 14, (GATE_X2 - GATE_X1) / 2, 24, Col(0.10f, 0.07f, 0.16f));
        // inner glow once the castle wakes
        float gl = clamp01(aw * 1.5f);
        if (gl > 0.01f)
        {
            rect(GATE_X1, WALL_Y, GATE_X2, GATE_TOP - 14, Col(1.0f, 0.82f, 0.4f, 0.55f * gl));
            dome(CX, GATE_TOP - 14, (GATE_X2 - GATE_X1) / 2, 24, Col(1.0f, 0.82f, 0.4f, 0.55f * gl));
        }
        // portcullis bars (visible once the bridge is down)
        float open = st().bridge;
        for (int j = 0; j < 6; j++)
            line(GATE_X1 + 6 + j * 11, WALL_Y, GATE_X1 + 6 + j * 11, GATE_TOP + 8 + 12 * open, 2.0f, withA(Col(0.35f, 0.30f, 0.38f), 0.9f * (1 - 0.6f * open)));
        // keystone & lantern window
        tri(CX - 8, GATE_TOP + 12, CX + 8, GATE_TOP + 12, CX, GATE_TOP + 24, Col(0.95f, 0.78f, 0.35f));
        float lit = clamp01(aw * 3.0f);
        circle(CX, 286, 7, mix(Col(0.2f, 0.14f, 0.3f), Col(1.0f, 0.88f, 0.45f), lit));
        if (lit > 0.01f) glow(CX, 286, 26, Col(1.0f, 0.85f, 0.4f, 0.5f * lit));
        endPopUp();
    }
}

void drawBridge()
{
    float a = stage(st().unfold, 0.76f, 0.88f);
    if (a <= 0.001f) return;
    float e = easeInOutCubic(clamp01(st().bridge));
    float shake = std::sin(g_t * 40.0f) * 3.0f * g_bridgeShake * g_bridgeShake;
    // free end moves from high on the gate down to the near bank
    float endY = lerp(320.0f, BRIDGE_LOW_Y, e);
    float halfH = lerp(28.0f, 46.0f, e);
    float halfT = 30.0f;
    float hx1 = CX - halfT, hx2 = CX + halfT, hy = BRIDGE_HINGE_Y;
    float fx1 = CX - halfH + shake, fx2 = CX + halfH + shake;
    if (!popAbs(CX, WALL_Y, a)) return;
    Col wood(0.58f, 0.38f, 0.24f);
    // chains
    float chainTop1x = GATE_X1 - 14, chainTop2x = GATE_X2 + 14, chainTopY = GATE_TOP + 24;
    Col ch(0.30f, 0.28f, 0.34f);
    line(chainTop1x, chainTopY, fx1, endY, 2.0f, withA(ch, 0.95f));
    line(chainTop2x, chainTopY, fx2, endY, 2.0f, withA(ch, 0.95f));
    for (int s = 0; s < 2; s++)
    {
        float x0 = s ? chainTop2x : chainTop1x, x1 = s ? fx2 : fx1;
        for (int j = 1; j < 8; j++)
            circle(lerp(x0, x1, j / 8.0f), lerp(chainTopY, endY, j / 8.0f), 2.2f, ch);
    }
    // planks
    float p[8] = { hx1, hy, hx2, hy, fx2, endY, fx1, endY };
    paperShadow(3, -3, 0.25f);
    poly(p, 4, wood);
    noShadow();
    int n = 7;
    for (int j = 0; j <= n; j++)
    {
        float t = j / (float)n;
        float yy = lerp(hy, endY, t), xa = lerp(hx1, fx1, t), xb = lerp(hx2, fx2, t);
        line(xa, yy, xb, yy, 1.6f, shade(wood, 0.62f));
        if (j < n)
        {
            float t2 = (j + 0.5f) / n, y2 = lerp(hy, endY, t2);
            tri(lerp(hx1, fx1, t2), y2, lerp(hx2, fx2, t2), y2, lerp(hx1, fx1, t2), y2 + 0.01f, withA(wood, 0));
        }
    }
    for (int j = 1; j < 4; j++)
    {
        float s = j / 4.0f;
        line(lerp(hx1, hx2, s), hy, lerp(fx1, fx2, s), endY, 1.2f, withA(shade(wood, 0.7f), 0.7f));
    }
    // plank highlights / rim beams
    line(hx1, hy, fx1, endY, 4.0f, shade(wood, 0.7f));
    line(hx2, hy, fx2, endY, 4.0f, shade(wood, 0.7f));
    line(fx1, endY, fx2, endY, 5.0f, shade(wood, 0.6f));
    // hinge
    circle(hx1, hy, 3.5f, Col(0.3f, 0.27f, 0.33f)); circle(hx2, hy, 3.5f, Col(0.3f, 0.27f, 0.33f));
    endPopUp();
}

// ---------- the castle bell ----------
void drawBell()
{
    float a = stage(st().unfold, 0.78f, 0.90f);
    if (a <= 0.001f) return;
    if (!popAbs(BELL_X, BANK_Y, a)) return;
    Col wood(0.50f, 0.33f, 0.22f), gold(1.0f, 0.82f, 0.28f);
    float px1 = BELL_X - 30, px2 = BELL_X + 30;
    paperShadow(2, -2, 0.25f);
    rect(px1 - 4, BANK_Y, px1 + 4, BELL_Y + 52, wood); rect(px2 - 4, BANK_Y, px2 + 4, BELL_Y + 52, wood);
    rect(px1 - 8, BELL_Y + 44, px2 + 8, BELL_Y + 54, shade(wood, 1.1f));
    tri(px1 - 12, BELL_Y + 54, px2 + 12, BELL_Y + 54, BELL_X, BELL_Y + 78, Col(0.62f, 0.30f, 0.30f));
    noShadow();
    line(px1, BANK_Y + 14, px1 + 18, BELL_Y + 42, 3, shade(wood, 0.8f)); line(px2, BANK_Y + 14, px2 - 18, BELL_Y + 42, 3, shade(wood, 0.8f));
    glPushMatrix();
    glTranslatef(BELL_X, BELL_Y + 44, 0); glRotatef(g_bellAng * 22.0f, 0, 0, 1);
    line(0, 0, 0, -8, 3, shade(wood, 0.7f));
    if (g_bellGlow > 0) glow(0, -30, 46, Col(1.0f, 0.9f, 0.5f, 0.45f * g_bellGlow));
    dome(0, -38, 19, 28, gold);
    rect(-21, -42, 21, -36, shade(gold, 0.85f));
    ellipse(0, -36, 23, 4, shade(gold, 0.75f));
    circle(0, -44, 5.5f, shade(gold, 0.6f));
    ellipse(-6, -24, 4, 11, withA(Col(1, 1, 0.85f), 0.5f));
    glPopMatrix();
    endPopUp();
}

// ---------- the tiny bird that pops out of the tower ----------
void drawBird()
{
    if (g_bird < 0) return;
    float up = g_bird < 0.4f ? g_bird / 0.4f : (g_bird > 2.0f ? (2.4f - g_bird) / 0.4f : 1.0f);
    float shake = (g_bird > 0.5f && g_bird < 1.9f) ? std::sin(g_bird * 22.0f) * 14.0f : 0.0f;
    float x = 500, y = 345 + 18 * up;
    glPushMatrix(); glTranslatef(x, y, 0); glScalef(1.5f, 1.5f * up, 1);
    ellipse(0, -2, 9, 8, Col(0.40f, 0.68f, 0.95f));
    glPushMatrix(); glTranslatef(0, 6, 0); glRotatef(shake, 0, 0, 1);
    circle(0, 4, 7, Col(0.45f, 0.74f, 1.0f));
    tri(6, 4, 12, 2, 6, 0, Col(1.0f, 0.7f, 0.2f));
    circle(2.5f, 6, 1.6f, Col(0.1f, 0.1f, 0.2f));
    tri(-3, 10, 0, 16, 2, 10, Col(0.3f, 0.55f, 0.9f));
    glPopMatrix();
    glPopMatrix();
}

// ---------- hit tests ----------
bool bridgeHit(float x, float y) { return x > CX - 55 && x < CX + 55 && y > 170 && y < 330; }
bool bellHit(float x, float y) { return inRect(x, y, BELL_X - 30, BANK_Y, BELL_X + 30, BELL_Y + 70); }
bool castleHit(float x, float y) { return inRect(x, y, 255, WALL_Y, 745, 470) && !bridgeHit(x, y); }
int windowHit(float x, float y)
{
    for (int i = 1; i < WINDOW_COUNT; i++)
    {
        float wx, wy, w, h; windowPos(i, wx, wy, w, h);
        if (i == 13) wy += 12.0f * 0 + 0;
        if (inRect(x, y, wx - w / 2 - 6, wy - h / 2 - 6, wx + w / 2 + 6, wy + h / 2 + 6)) return i;
    }
    return -1;
}

// ---------- story props ----------
void drawFragment(float x, float y, float s, float rot, float glowA)
{
    if (glowA > 0) glow(x, y, 46 * s, Col(1.0f, 0.88f, 0.45f, 0.5f * glowA));
    glPushMatrix(); glTranslatef(x, y, 0); glRotatef(rot, 0, 0, 1); glScalef(s, s, 1);
    paperShadow(2, -2, 0.3f);
    float p[] = { -13, -18, 12, -17, 15, -5, 11, 4, 14, 17, -12, 18, -15, 6, -11, -4 };
    poly(p, 8, Col(1.0f, 0.95f, 0.78f));
    noShadow();
    for (int i = 0; i < 5; i++) line(-9, 11 - i * 6.5f, 9 - (i % 2) * 4, 11 - i * 6.5f, 1.4f, Col(0.55f, 0.38f, 0.2f, 0.7f));
    star(0, 0, 4, 1.8f, 5, g_t * 40, Col(1.0f, 0.78f, 0.25f, 0.9f));
    glPopMatrix();
}

void drawStoryPage(float cx, float cy, float s, float fill, float glowA, bool blankEnd)
{
    glow(cx, cy, 190 * s, Col(1.0f, 0.9f, 0.55f, 0.45f * glowA));
    glow(cx, cy, 120 * s, Col(1.0f, 0.97f, 0.85f, 0.4f * glowA));
    glPushMatrix(); glTranslatef(cx, cy, 0); glScalef(s, s, 1);
    paperShadow(4, -4, 0.3f);
    roundRect(-82, -105, 82, 105, 6, Col(1.0f, 0.96f, 0.82f));
    noShadow();
    ring(0, 0, 0, 0, Col(0, 0, 0, 0));
    rect(-72, -95, 72, 95, Col(0.99f, 0.92f, 0.72f));
    // inked castle illustration
    Col ink = mix(Col(0.55f, 0.45f, 0.35f), Col(0.55f, 0.35f, 0.75f), clamp01(fill));
    rect(-52, -60, 52, -10, withA(ink, 0.9f));
    rect(-64, -60, -40, 20, withA(ink, 0.9f));
    tri(-70, 20, -34, 20, -52, 56, Col(0.85f, 0.40f, 0.60f, 0.35f + 0.65f * fill));
    rect(40, -60, 64, 10, withA(ink, 0.9f));
    tri(34, 10, 70, 10, 52, 46, Col(0.60f, 0.42f, 0.90f, 0.35f + 0.65f * fill));
    rect(-12, -60, 12, 0, shade(ink, 0.8f));
    tri(-22, 0, 22, 0, 0, 48, Col(0.96f, 0.76f, 0.28f, 0.35f + 0.65f * fill));
    dome(0, -60, 10, 18, Col(0.20f, 0.12f, 0.25f));
    if (blankEnd && fill < 1.0f)
    {
        // the missing ending: a pale blank corner with a dashed outline
        rect(8, -92, 70, -64, Col(1.0f, 0.99f, 0.93f));
        for (int i = 0; i < 8; i++) { line(8 + i * 8.0f, -92, 12 + i * 8.0f, -92, 1.4f, Col(0.6f, 0.45f, 0.3f)); line(8 + i * 8.0f, -64, 12 + i * 8.0f, -64, 1.4f, Col(0.6f, 0.45f, 0.3f)); }
        textCentered(39, -84, "?", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.6f, 0.45f, 0.3f, 0.7f));
    }
    else if (fill >= 1.0f)
        for (int i = 0; i < 5; i++) star(-40 + i * 20, -78, 5, 2, 5, g_t * 50 + i * 20, Col(1.0f, 0.85f, 0.3f));
    glPopMatrix();
}

void drawSymbol(int which, float x, float y, float r, float glowA, bool lit)
{
    float pulse = 1.0f + 0.05f * std::sin(g_t * 3 + which);
    if (glowA > 0 || lit) glow(x, y, r * 2.4f * pulse, Col(1.0f, 0.85f, 0.45f, 0.30f + 0.35f * (lit ? 1.0f : glowA)));
    circle(x, y, r + 5, Col(0.55f, 0.40f, 0.28f));
    circle(x, y, r, lit ? Col(1.0f, 0.95f, 0.78f) : Col(0.93f, 0.88f, 0.78f));
    glPushMatrix(); glTranslatef(x, y, 0); glScalef(r / 34.0f * pulse, r / 34.0f * pulse, 1);
    float a = lit ? 1.0f : 0.78f;
    if (which == 0)                                    // brave heart
    {
        Col c(0.92f, 0.22f, 0.32f, a);
        circle(-9, 7, 11, c); circle(9, 7, 11, c); tri(-19, 3, 19, 3, 0, -22, c);
        circle(-11, 11, 3.5f, Col(1, 1, 1, 0.6f * a));
    }
    else if (which == 1)                               // blooming flower
    {
        for (int i = 0; i < 6; i++) { float an = i * 1.047f + g_t * 0.3f; circle(std::cos(an) * 11, 4 + std::sin(an) * 11, 8, Col(1.0f, 0.55f, 0.75f, a)); }
        circle(0, 4, 7, Col(1.0f, 0.88f, 0.3f, a)); line(0, -3, 0, -22, 3, Col(0.3f, 0.65f, 0.35f, a));
    }
    else                                               // golden key
    {
        Col c(0.95f, 0.72f, 0.18f, a);
        ring(0, 9, 6, 12, c); rect(-2.5f, -20, 2.5f, 4, c); rect(2, -20, 10, -15, c); rect(2, -11, 8, -7, c);
    }
    glPopMatrix();
}
}
