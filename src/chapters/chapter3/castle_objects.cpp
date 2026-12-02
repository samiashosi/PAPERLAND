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
static float g_t = 0.0f, g_flutter = 0.0f, g_bridgeShake = 0.0f, g_chestShake = 0.0f;
static float g_flagWave[FLAG_COUNT];

void init() { g_t = 0; g_flutter = g_bridgeShake = g_chestShake = 0; for (int i = 0; i < FLAG_COUNT; i++) g_flagWave[i] = 0; }
void update(float dt)
{
    g_t += dt;
    g_flutter -= dt * 0.8f; if (g_flutter < 0) g_flutter = 0;
    g_bridgeShake -= dt * 1.6f; if (g_bridgeShake < 0) g_bridgeShake = 0;
    g_chestShake -= dt * 1.6f; if (g_chestShake < 0) g_chestShake = 0;
}
void flagFlutter(float a) { g_flutter = clampf(g_flutter + a, 0.0f, 2.0f); }
void bridgePoke() { g_bridgeShake = 1.0f; }
void chestPoke() { g_chestShake = 1.0f; }
float chestTopX() { return CHEST_X; }
float chestTopY() { return CHEST_Y + 52.0f; }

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
    return clamp01((aw - 0.65f * i / (WINDOW_COUNT - 1)) / 0.35f);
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
        for (int s = 0; s < 2; s++)
        {
            float tx = FAR_TOWER_X[s];
            tower(tx, 52, WALL_Y, 340, 1.0f);
            cone(tx, 346, 36, 66, s ? Col(0.30f, 0.62f, 0.66f) : Col(0.34f, 0.66f, 0.64f));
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
        float wa = (i < 3 || i == 5 || i == 14 || i == 15 || i == 12 || i == 13) ? aWall : aWin;
        if (i == 10 || i == 11) wa = aBack;
        if (wa > 0.7f) window(i, 1.0f);
    }
    // ---- flags
    if (aRoof > 0.7f)
        for (int i = 0; i < FLAG_COUNT; i++) flag(i, 1.0f);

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

// ---------- chest ----------
void drawChest()
{
    float rv = smooth(st().chestReveal);
    if (rv <= 0.01f) return;
    float open = easeOutCubic(clamp01(st().chestOpen));
    float sh = std::sin(g_t * 38.0f) * 3.0f * g_chestShake * g_chestShake;
    float x = CHEST_X + sh, y = CHEST_Y + 6 * (1 - rv);
    float s = 1.25f * (0.4f + 0.6f * rv);
    // glow on the ground
    if (rv > 0.5f) glow(CHEST_X, CHEST_Y + 14, 70 + 60 * open, Col(1.0f, 0.85f, 0.35f, 0.14f + 0.20f * open));
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1);
    ellipse(0, -2, 38, 6, Col(0, 0, 0, 0.25f));
    Col wood(0.55f, 0.34f, 0.22f), gold(1.0f, 0.82f, 0.28f);
    // body
    paperShadow(2, -2, 0.25f);
    roundRect(-32, 0, 32, 30, 4, wood);
    noShadow();
    for (int j = 0; j < 4; j++) line(-30, 6 + j * 7, 30, 6 + j * 7, 1.0f, shade(wood, 0.7f));
    rect(-32, 0, -24, 30, gold); rect(24, 0, 32, 30, gold);
    rect(-32, 12, 32, 17, withA(gold, 0.9f));
    // inner glow rising from the box
    if (open > 0.02f)
    {
        rect(-28, 26, 28, 30, Col(1.0f, 0.88f, 0.4f));
        glow(0, 34, 52, Col(1.0f, 0.88f, 0.4f, 0.45f * open));
        for (int r = 0; r < 7; r++)
        {
            float an = 1.57f + (r - 3) * 0.28f + std::sin(g_t * 2 + r) * 0.05f;
            line(0, 30, std::cos(an) * 90 * open, 30 + std::sin(an) * 90 * open, 3.0f, Col(1.0f, 0.9f, 0.5f, 0.25f * open));
        }
    }
    // lid: pivots on the left hinge
    glPushMatrix();
    glTranslatef(-30, 30, 0);
    glRotatef(open * 105.0f, 0, 0, 1);
    glTranslatef(30, -30, 0);
    dome(0, 30, 32, 16, wood);
    rect(-32, 30, 32, 33, shade(wood, 0.8f));
    rect(-32, 30, -24, 40, gold); rect(24, 30, 32, 40, gold);
    line(-26, 36, 26, 36, 1.0f, withA(shade(wood, 0.6f), 0.7f));
    glPopMatrix();
    // lock
    if (open < 0.5f)
    {
        roundRect(-6, 18, 6, 32, 2, gold);
        circle(0, 25, 2.2f, Col(0.3f, 0.2f, 0.1f));
    }
    glPopMatrix();
}

// ---------- hit tests ----------
bool bridgeHit(float x, float y) { return x > CX - 55 && x < CX + 55 && y > 170 && y < 330; }
bool chestHit(float x, float y)
{
    if (st().chestReveal < 0.5f) return false;
    return inRect(x, y, CHEST_X - 46, CHEST_Y - 6, CHEST_X + 46, CHEST_Y + 54);
}
bool castleHit(float x, float y) { return inRect(x, y, 255, WALL_Y, 745, 470) && !bridgeHit(x, y); }
}
