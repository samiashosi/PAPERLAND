// ============================================================
// village_objects.cpp - tower, windmill, market, fountain, houses
// Each object has a "broken" and a "restored" look driven by the
// eased values in village::st() (windSpeed, fountainFlow, marketLife,
// clockLife, worldLife).
// ============================================================
#include <GL/freeglut.h>
#include <cmath>
#include <vector>

#include "chapters/chapter2/village_objects.h"
#include "chapters/chapter2/village_layout.h"
#include "chapters/chapter2/village_state.h"

using namespace pl;
using namespace village;

namespace village_obj
{
// ------------------------------------------------------------
// state
// ------------------------------------------------------------
static float g_t = 0.0f;
static float g_fruitBounce[4];          // seconds left of each fruit's hop
static float g_bakeryPulse, g_flowerPulse, g_clockPulse, g_basketPulse, g_fountPulse, g_millPulse;
static float g_bell = 0.0f;             // extra bell swing from a click (decays)
static float g_stoppedBlades = 18.0f;   // pose while the windmill is stopped

static float g_housePulse[3] = { 0, 0, 0 };

void init()
{
    g_t = 0.0f;
    for (int i = 0; i < 4; i++) g_fruitBounce[i] = 0.0f;
    g_bakeryPulse = g_flowerPulse = g_clockPulse = g_basketPulse = g_fountPulse = g_millPulse = 0.0f;
    g_bell = 0.0f;
}

static float dec(float v, float dt) { return v - dt > 0.0f ? v - dt : 0.0f; }

void update(float dt)
{
    g_t += dt;
    for (int i = 0; i < 4; i++) g_fruitBounce[i] = dec(g_fruitBounce[i], dt);
    g_bakeryPulse = dec(g_bakeryPulse, dt); g_flowerPulse = dec(g_flowerPulse, dt);
    g_clockPulse = dec(g_clockPulse, dt); g_basketPulse = dec(g_basketPulse, dt);
    g_fountPulse = dec(g_fountPulse, dt); g_millPulse = dec(g_millPulse, dt);
    for (int i = 0; i < 3; i++) g_housePulse[i] = dec(g_housePulse[i], dt);
    g_bell = g_bell - dt * 0.6f > 0.0f ? g_bell - dt * 0.6f : 0.0f;
}


// ------------------------------------------------------------
// gears (inventory art, also used in the mechanism close-up)
// ------------------------------------------------------------
static void toothedDisc(float x, float y, float r, int teeth, float rot, float toothH, const Col& c)
{
    std::vector<float> p;
    for (int i = 0; i < teeth; i++)
    {
        float a0 = rot + i * 360.0f / teeth;
        float step = 360.0f / teeth;
        float ang[4] = { a0, a0 + step * 0.22f, a0 + step * 0.5f, a0 + step * 0.72f };
        float rr[4] = { r, r + toothH, r + toothH, r };
        for (int k = 0; k < 4; k++)
        {
            float a = ang[k] * PI / 180.0f;
            p.push_back(x + std::cos(a) * rr[k]);
            p.push_back(y + std::sin(a) * rr[k]);
        }
    }
    poly(p.data(), (int)(p.size() / 2), c);
}

void drawGear(float x, float y, float r, int type, float rot, float alpha, bool shine)
{
    if (alpha <= 0.0f) return;
    float a = alpha;
    if (type == 0)           // GOLDEN: gold + bronze, medium, decorative round centre
    {
        if (shine) glow(x, y, r * 2.2f, Col(1.0f, 0.85f, 0.30f, 0.5f * a));
        paperShadow(2, -2, 0.25f * a);
        toothedDisc(x, y, r * 0.82f, 10, rot, r * 0.20f, Col(0.72f, 0.46f, 0.18f, a));
        noShadow();
        circle(x, y, r * 0.82f, Col(0.98f, 0.78f, 0.25f, a));
        ring(x, y, r * 0.60f, r * 0.68f, Col(0.78f, 0.52f, 0.16f, a));
        for (int i = 0; i < 5; i++)                                   // five spoke holes
        {
            float an = (rot + i * 72.0f + 36.0f) * PI / 180.0f;
            circle(x + std::cos(an) * r * 0.38f, y + std::sin(an) * r * 0.38f, r * 0.11f, Col(0.62f, 0.38f, 0.12f, a));
        }
        circle(x, y, r * 0.22f, Col(0.78f, 0.52f, 0.16f, a));
        circle(x, y, r * 0.12f, Col(1.0f, 0.92f, 0.55f, a));
    }
    else if (type == 1)      // SILVER: smaller, finer teeth, engraved star pattern
    {
        if (shine) glow(x, y, r * 2.0f, Col(0.85f, 0.92f, 1.0f, 0.45f * a));
        paperShadow(2, -2, 0.25f * a);
        toothedDisc(x, y, r * 0.86f, 16, rot, r * 0.13f, Col(0.55f, 0.58f, 0.66f, a));
        noShadow();
        circle(x, y, r * 0.86f, Col(0.84f, 0.87f, 0.92f, a));
        ring(x, y, r * 0.70f, r * 0.74f, Col(0.60f, 0.64f, 0.72f, a));
        ring(x, y, r * 0.48f, r * 0.52f, Col(0.60f, 0.64f, 0.72f, a));
        star(x, y, r * 0.44f, r * 0.20f, 8, rot * 0.5f, Col(0.66f, 0.70f, 0.80f, a));
        circle(x, y, r * 0.15f, Col(0.95f, 0.97f, 1.0f, a));
        for (int i = 0; i < 8; i++)
        {
            float an = (rot + i * 45.0f) * PI / 180.0f;
            circle(x + std::cos(an) * r * 0.60f, y + std::sin(an) * r * 0.60f, r * 0.045f, Col(0.5f, 0.54f, 0.62f, a));
        }
    }
    else                     // CRYSTAL: blue translucent faceted shape with glowing core
    {
        float pulse = 0.75f + 0.25f * std::sin(g_t * 3.0f);
        glow(x, y, r * 2.4f, Col(0.45f, 0.78f, 1.0f, 0.5f * a * pulse));
        paperShadow(2, -2, 0.2f * a);
        toothedDisc(x, y, r * 0.80f, 8, rot, r * 0.30f, Col(0.38f, 0.64f, 0.92f, 0.92f * a));
        noShadow();
        circle(x, y, r * 0.80f, Col(0.52f, 0.78f, 1.0f, 0.92f * a));
        star(x, y, r * 0.78f, r * 0.34f, 8, rot + 22.5f, Col(0.72f, 0.90f, 1.0f, 0.75f * a));
        star(x, y, r * 0.50f, r * 0.22f, 6, -rot, Col(0.35f, 0.62f, 0.95f, 0.75f * a));
        circle(x, y, r * 0.26f, Col(0.88f, 0.97f, 1.0f, a));
        circle(x - r * 0.07f, y + r * 0.08f, r * 0.10f, Col(1, 1, 1, a));
    }
}

// ------------------------------------------------------------
// clock face (+ hands that return after restoration)
// ------------------------------------------------------------
void drawClockFace(float cx, float cy, float r, float life)
{
    circle(cx, cy, r + 5, Col(0.48f, 0.29f, 0.15f));
    circle(cx, cy, r, Col(1.0f, 0.93f, 0.70f));
    ring(cx, cy, r - 4, r - 1, Col(0.78f, 0.56f, 0.26f));
    static const char* roman[12] = { "XII", "I", "II", "III", "IIII", "V", "VI", "VII", "VIII", "IX", "X", "XI" };
    for (int i = 0; i < 12; i++)
    {
        float a = i * 2.0f * PI / 12.0f;
        float x1 = cx + std::sin(a) * (r - 8), y1 = cy + std::cos(a) * (r - 8);
        float x2 = cx + std::sin(a) * (r - 13), y2 = cy + std::cos(a) * (r - 13);
        line(x1, y1, x2, y2, (i % 3 == 0) ? 2.6f : 1.4f, Col(0.40f, 0.24f, 0.12f));
        if (r > 60 && (i % 3 == 0))
        {
            float tx = cx + std::sin(a) * (r - 24), ty = cy + std::cos(a) * (r - 24);
            textCentered(tx, ty - 4, roman[i], GLUT_BITMAP_HELVETICA_12, Col(0.40f, 0.24f, 0.12f));
        }
    }
    // hands: missing until the clock is restored, then they return and tick
    if (life > 0.02f)
    {
        float tick = std::floor(g_t * 1.0f);                       // one step per second
        float frac = g_t - tick;
        float step = tick + (frac > 0.85f ? (frac - 0.85f) / 0.15f : 0.0f);   // a quick "tick" snap
        float minA = (step * 6.0f * 6.0f + 60.0f) * PI / 180.0f;    // 36 deg per second: easy to see
        float hrA = (step * 3.0f + 300.0f) * PI / 180.0f;
        float k = easeOutBack(clamp01(life));
        paperShadow(1, -1, 0.2f * life);
        line(cx, cy, cx + std::sin(hrA) * r * 0.50f * k, cy + std::cos(hrA) * r * 0.50f * k, 4.2f, Col(0.95f, 0.72f, 0.18f, life));
        line(cx, cy, cx + std::sin(minA) * r * 0.78f * k, cy + std::cos(minA) * r * 0.78f * k, 2.8f, Col(0.98f, 0.80f, 0.26f, life));
        noShadow();
    }
    circle(cx, cy, r * 0.12f, Col(0.80f, 0.52f, 0.18f));
}

// ------------------------------------------------------------
// CLOCK TOWER
// ------------------------------------------------------------
void drawClockTower()
{
    const State& s = st();
    float x = CLOCK_X, b = CLOCK_BASE, life = s.clockLife;
    float pulse = 1.0f + 0.04f * std::sin(g_t * 10.0f) * (g_clockPulse > 0 ? 1.0f : 0.0f);

    ellipse(x + 6, b - 4, 96, 12, Col(0.15f, 0.22f, 0.10f, 0.22f));

    // warm golden light once restored
    if (life > 0.01f) glow(x, b + 150, 210, Col(1.0f, 0.86f, 0.40f, 0.30f * life));

    // body
    paperShadow(7, -6, 0.24f);
    rectGrad(x - 56, b, x + 56, b + 143, Col(0.77f, 0.42f, 0.27f), Col(0.96f, 0.72f, 0.48f));
    noShadow();
    tri(x + 26, b, x + 56, b, x + 56, b + 143, Col(0.66f, 0.34f, 0.23f));          // shaded side
    rect(x - 56, b, x - 47, b + 143, Col(0.94f, 0.69f, 0.43f));
    for (int i = 0; i < 7; i++)                                                    // brick courses
        line(x - 47, b + 12 + i * 20, x + 52, b + 12 + i * 20, 1.0f, Col(0.55f, 0.28f, 0.18f, 0.35f));
    rect(x - 60, b + 135, x + 60, b + 145, Col(0.60f, 0.30f, 0.20f));              // cornice
    rect(x - 60, b, x + 60, b + 8, Col(0.58f, 0.40f, 0.30f));                      // plinth

    // door (wooden, arched) with a little step
    rect(x - 22, b - 6, x + 22, b + 2, Col(0.62f, 0.58f, 0.52f));
    dome(x, b + 28, 17, 14, Col(0.36f, 0.22f, 0.15f));
    rect(x - 17, b + 2, x + 17, b + 28, Col(0.40f, 0.24f, 0.16f));
    line(x, b + 2, x, b + 40, 1.4f, Col(0.26f, 0.15f, 0.10f));
    circle(x + 8, b + 16, 1.8f, Col(0.95f, 0.78f, 0.30f));

    // visible mechanism: two small cogs on the sides, turning after restoration
    float cogRot = s.gearSpin;
    for (int side = -1; side <= 1; side += 2)
    {
        float cx = x + side * 36, cy = b + 62;
        toothedDisc(cx, cy, 8, 8, side * cogRot * 1.6f, 3.0f, Col(0.62f, 0.44f, 0.22f));
        circle(cx, cy, 6.5f, Col(0.82f, 0.62f, 0.30f));
        circle(cx, cy, 2.4f, Col(0.45f, 0.30f, 0.15f));
    }

    // clock face
    glPushMatrix();
    glTranslatef(x, CLOCK_FACE_Y, 0);
    glScalef(pulse, pulse, 1);
    glTranslatef(-x, -CLOCK_FACE_Y, 0);
    drawClockFace(x, CLOCK_FACE_Y, CLOCK_FACE_R, life);
    glPopMatrix();
    if (life < 0.5f)                                  // stopped: a faint "missing hands" socket
    {
        circle(x, CLOCK_FACE_Y, 5, Col(0.55f, 0.40f, 0.22));
        circle(x, CLOCK_FACE_Y, 2.5f, Col(0.30f, 0.20f, 0.12));
    }

    // belfry with a swinging bell
    paperShadow(4, -4, 0.2f);
    rect(x - 42, b + 145, x + 42, b + 190, Col(0.84f, 0.58f, 0.38f));
    noShadow();
    for (int side = -1; side <= 1; side += 2)
    {
        dome(x + side * 22, b + 150, 11, 22, Col(0.30f, 0.20f, 0.16f));
        rect(x + side * 22 - 11, b + 150, x + side * 22 + 11, b + 168, Col(0.30f, 0.20f, 0.16f));
    }
    rect(x - 42, b + 185, x + 42, b + 192, Col(0.62f, 0.32f, 0.22f));
    // bell
    float swing = (std::sin(g_t * 3.2f) * 16.0f * life) + std::sin(g_t * 9.0f) * 22.0f * g_bell;
    glPushMatrix();
    glTranslatef(x, b + 182, 0);
    glRotatef(swing, 0, 0, 1);
    paperShadow(1.5f, -1.5f, 0.2f);
    dome(0, -30, 12, 18, Col(0.95f, 0.74f, 0.22f));
    rect(-12, -34, 12, -29, Col(0.85f, 0.62f, 0.16f));
    noShadow();
    circle(0, -34, 3.2f, Col(0.55f, 0.36f, 0.12f));
    glPopMatrix();

    // roof
    paperShadow(5, -5, 0.22f);
    tri(x - 64, b + 190, x + 64, b + 190, x, b + 272, Col(0.60f, 0.23f, 0.22f));
    noShadow();
    tri(x, b + 272, x + 64, b + 190, x + 28, b + 190, Col(0.76f, 0.33f, 0.28f));
    line(x - 58, b + 192, x, b + 270, 2.0f, Col(0.86f, 0.55f, 0.30f));
    line(x + 58, b + 192, x, b + 270, 2.0f, Col(0.86f, 0.55f, 0.30f));

    // magical crystal set into the roof: dim when broken, glowing when restored
    float cy2 = b + 226;
    float cglow = 0.15f + 0.85f * life * (0.8f + 0.2f * std::sin(g_t * 4.0f));
    circle(x, cy2, 15, Col(0.50f, 0.30f, 0.16f));
    if (life > 0.01f) glow(x, cy2, 52, Col(0.60f, 0.85f, 1.0f, 0.65f * cglow));
    float cp[] = { x, cy2 + 12, x + 8, cy2, x, cy2 - 12, x - 8, cy2 };
    poly(cp, 4, mix(Col(0.55f, 0.58f, 0.66f), Col(0.55f, 0.85f, 1.0f), life));
    tri(x, cy2 + 12, x + 8, cy2, x, cy2, Col(1, 1, 1, 0.25f + 0.4f * life));

    // flagpole + flag (flutters only when the village is alive)
    line(x, b + 272, x, b + 306, 2.0f, Col(0.45f, 0.30f, 0.18f));
    float fl = std::sin(g_t * 5.0f) * 4.0f * (0.1f + 0.9f * s.worldLife);
    float fp[] = { x, b + 303, x + 14, b + 301 + fl, x + 28, b + 298 - fl * 0.5f, x + 28, b + 288 - fl * 0.5f, x + 14, b + 291 + fl, x, b + 292 };
    poly(fp, 6, Col(0.95f, 0.45f, 0.35f));
}

// ------------------------------------------------------------
// WINDMILL
// ------------------------------------------------------------
void windmillBlade(float len, float alpha)
{
    // lattice sail pointing up from the hub
    paperShadow(2, -2, 0.16f * alpha);
    rect(-2.6f, 8, 2.6f, len, Col(0.55f, 0.36f, 0.20f, alpha));
    float w = len * 0.17f;
    rect(2.6f, len * 0.26f, 2.6f + w, len, Col(0.97f, 0.90f, 0.72f, alpha));
    noShadow();
    for (int i = 0; i < 4; i++)
        line(2.6f, len * 0.26f + i * (len * 0.74f) / 4.0f, 2.6f + w, len * 0.26f + i * (len * 0.74f) / 4.0f, 1.4f, Col(0.55f, 0.36f, 0.20f, alpha));
    line(2.6f + w, len * 0.26f, 2.6f + w, len, 1.6f, Col(0.55f, 0.36f, 0.20f, alpha));
    tri(2.6f, len * 0.30f, 2.6f + w, len * 0.30f, 2.6f, len * 0.50f, Col(0.88f, 0.38f, 0.30f, 0.55f * alpha));
}

void drawWindmill()
{
    const State& s = st();
    float x = WIND_X, b = WIND_BASE;
    ellipse(x + 6, b - 3, 60, 8, Col(0.15f, 0.22f, 0.10f, 0.22f));

    // layered wooden body (tapering)
    paperShadow(5, -5, 0.22f);
    float body[] = { x - 46, b, x + 46, b, x + 30, b + 92, x - 30, b + 92 };
    poly(body, 4, Col(0.82f, 0.52f, 0.34f));
    noShadow();
    float side[] = { x + 8, b, x + 46, b, x + 30, b + 92, x + 8, b + 92 };
    poly(side, 4, Col(0.70f, 0.40f, 0.27f));
    for (int i = 1; i < 6; i++)                                      // planks
    {
        float yy = b + i * 15.0f, k = i * 15.0f / 92.0f, hw = lerp(46, 30, k);
        line(x - hw, yy, x + hw, yy, 1.1f, Col(0.52f, 0.30f, 0.20f, 0.4f));
    }
    rect(x - 48, b, x + 48, b + 7, Col(0.55f, 0.40f, 0.30f));        // stone footing

    // doorway with curved top, little windows
    dome(x, b + 36, 13, 12, Col(0.36f, 0.22f, 0.15f));
    rect(x - 13, b + 6, x + 13, b + 36, Col(0.40f, 0.24f, 0.16f));
    circle(x + 6, b + 20, 1.6f, Col(0.95f, 0.78f, 0.30f));
    for (int side2 = -1; side2 <= 1; side2 += 2)
    {
        float wx = x + side2 * 17, wy = b + 62;
        rect(wx - 5, wy - 6, wx + 5, wy + 6, Col(0.52f, 0.78f, 0.92f));
        line(wx, wy - 6, wx, wy + 6, 1.2f, Col(0.5f, 0.32f, 0.2f));
        line(wx - 5, wy, wx + 5, wy, 1.2f, Col(0.5f, 0.32f, 0.2f));
        rect(wx - 7, wy - 7, wx - 5, wy + 7, Col(0.60f, 0.30f, 0.24f));
        rect(wx + 5, wy - 7, wx + 7, wy + 7, Col(0.60f, 0.30f, 0.24f));
    }

    // cap roof
    paperShadow(4, -4, 0.2f);
    tri(x - 40, b + 92, x + 40, b + 92, x, b + 130, Col(0.66f, 0.26f, 0.24f));
    noShadow();
    tri(x, b + 130, x + 40, b + 92, x + 16, b + 92, Col(0.78f, 0.34f, 0.28f));

    // blades: stopped (slightly tilted) until the Golden Gear is found
    float ang = s.windmillAngle + g_stoppedBlades + (g_millPulse > 0 ? std::sin(g_millPulse * 18.0f) * 4.0f : 0.0f);
    float hubY = WIND_HUB_Y;
    glPushMatrix();
    glTranslatef(x, hubY, 0);
    glRotatef(ang, 0, 0, 1);
    for (int i = 0; i < 4; i++)
    {
        glPushMatrix();
        glRotatef(-i * 90.0f, 0, 0, 1);
        windmillBlade(88.0f, 1.0f);
        glPopMatrix();
    }
    circle(0, 0, 11, Col(0.60f, 0.35f, 0.18f));
    circle(0, 0, 5.5f, Col(1.0f, 0.83f, 0.44f));
    glPopMatrix();

    // motion shimmer once it turns
    if (s.windSpeed > 0.2f)
        glow(x, hubY, 100, Col(1.0f, 0.95f, 0.7f, 0.10f * s.windSpeed));
    // little fence by the doorway
    for (int i = 0; i < 5; i++)
    {
        float fx = x + 56 + i * 11;
        rect(fx - 2, b - 4 + (i % 2), fx + 2, b + 11, Col(0.80f, 0.60f, 0.38f));
        tri(fx - 2, b + 11, fx + 2, b + 11, fx, b + 15, Col(0.80f, 0.60f, 0.38f));
    }
    rect(x + 52, b + 3, x + 112, b + 6, Col(0.66f, 0.46f, 0.28f));
}

// ------------------------------------------------------------
// MARKETPLACE
// ------------------------------------------------------------
static void fruit(int kind, float x, float y, float r)
{
    switch (kind)
    {
    case 0:  // apple
        circle(x - r * 0.3f, y, r * 0.78f, Col(0.90f, 0.22f, 0.22f));
        circle(x + r * 0.3f, y, r * 0.78f, Col(0.90f, 0.22f, 0.22f));
        circle(x - r * 0.25f, y + r * 0.2f, r * 0.25f, Col(1.0f, 0.65f, 0.6f, 0.7f));
        line(x, y + r * 0.7f, x + r * 0.15f, y + r * 1.2f, 1.6f, Col(0.4f, 0.26f, 0.12f));
        leafShape(x + r * 0.1f, y + r * 1.0f, r * 0.8f, r * 0.4f, 30, Col(0.35f, 0.66f, 0.30f));
        break;
    case 1:  // pear
        circle(x, y - r * 0.2f, r * 0.9f, Col(0.78f, 0.86f, 0.30f));
        circle(x, y + r * 0.55f, r * 0.58f, Col(0.78f, 0.86f, 0.30f));
        circle(x - r * 0.3f, y - r * 0.1f, r * 0.2f, Col(1.0f, 1.0f, 0.7f, 0.6f));
        line(x, y + r * 1.0f, x + r * 0.2f, y + r * 1.4f, 1.6f, Col(0.4f, 0.26f, 0.12f));
        break;
    case 2:  // orange
        circle(x, y, r, Col(0.98f, 0.60f, 0.15f));
        circle(x - r * 0.3f, y + r * 0.3f, r * 0.25f, Col(1.0f, 0.82f, 0.5f, 0.7f));
        circle(x, y + r * 0.95f, r * 0.2f, Col(0.35f, 0.62f, 0.28f));
        break;
    default: // grapes
        for (int i = 0; i < 6; i++)
        {
            float gx = x + ((i % 3) - 1) * r * 0.55f + ((i / 3) ? r * 0.27f : 0.0f);
            float gy = y + (1 - i / 3) * r * 0.55f - r * 0.35f * (i / 3);
            circle(gx, gy, r * 0.42f, Col(0.55f, 0.28f, 0.70f));
            circle(gx - r * 0.12f, gy + r * 0.12f, r * 0.12f, Col(0.85f, 0.7f, 0.95f, 0.7f));
        }
        leafShape(x, y + r * 0.9f, r, r * 0.45f, 50, Col(0.35f, 0.66f, 0.30f));
    }
}

static void lantern(float x, float y, float life)
{
    line(x, y, x, y + 12, 1.2f, Col(0.4f, 0.3f, 0.2f));
    glow(x, y - 6, 22, Col(1.0f, 0.85f, 0.45f, 0.14f + 0.35f * life));
    roundRect(x - 5, y - 16, x + 5, y, 3, Col(1.0f, 0.82f, 0.40f));
    rect(x - 6, y, x + 6, y + 2, Col(0.5f, 0.3f, 0.2f));
}

static void awning(float cx, float base, float half, const Col& c1, const Col& c2, float wave)
{
    float y0 = base + 62, y1 = base + 88;
    paperShadow(3, -3, 0.22f);
    rect(cx - half - 4, y0, cx + half + 4, y1, Col(0.95f, 0.92f, 0.85f));
    noShadow();
    int n = 6;
    float w = (half * 2 + 8) / n;
    for (int i = 0; i < n; i++)
    {
        float x0 = cx - half - 4 + i * w;
        rect(x0, y0, x0 + w, y1, (i % 2) ? c1 : c2);
        float off = std::sin(g_t * 2.0f + i) * wave;
        circle(x0 + w * 0.5f, y0 + off * 0.3f, w * 0.5f, (i % 2) ? c1 : c2);       // scalloped hem
    }
}

static void booth(float cx, float base, const Col& wall, const Col& c1, const Col& c2)
{
    float half = BOOTH_HALF;
    paperShadow(4, -4, 0.2f);
    rect(cx - half, base, cx + half, base + 62, wall);
    noShadow();
    rect(cx - half, base, cx - half + 5, base + 62, shade(wall, 0.82f));
    rect(cx + half - 5, base, cx + half, base + 62, shade(wall, 0.82f));
    // wooden counter
    paperShadow(2, -2, 0.2f);
    rect(cx - half - 3, base, cx + half + 3, base + 26, Col(0.70f, 0.46f, 0.28f));
    noShadow();
    rect(cx - half - 3, base + 22, cx + half + 3, base + 27, Col(0.82f, 0.58f, 0.36f));
    for (int i = 0; i < 4; i++)
        line(cx - half + 8 + i * 19, base + 2, cx - half + 8 + i * 19, base + 21, 1.0f, Col(0.5f, 0.3f, 0.18f, 0.5f));
    awning(cx, base, half, c1, c2, 1.5f * (0.2f + 0.8f * st().worldLife));
}

static void sign(float cx, float y, const char* t, const Col& c)
{
    line(cx - 20, y + 10, cx - 20, y + 2, 1.2f, Col(0.4f, 0.3f, 0.2f));
    line(cx + 20, y + 10, cx + 20, y + 2, 1.2f, Col(0.4f, 0.3f, 0.2f));
    float sw = std::sin(g_t * 2.2f) * 1.2f * (0.1f + 0.9f * st().worldLife);
    paperShadow(1.5f, -1.5f, 0.2f);
    roundRect(cx - 28 + sw, y - 12, cx + 28 + sw, y + 3, 4, c);
    noShadow();
    textCentered(cx + sw, y - 8, t, GLUT_BITMAP_HELVETICA_10, Col(0.32f, 0.18f, 0.10f));
}

static void breadAndPastry(float cx, float base, float pulse)
{
    // loaves on the counter and a hanging pretzel sign
    for (int i = 0; i < 3; i++)
    {
        float bx = cx - 22 + i * 22, by = base + 33 + (pulse > 0 ? std::fabs(std::sin(pulse * 14.0f + i)) * 4.0f : 0.0f);
        ellipse(bx, by, 10, 5.5f, Col(0.90f, 0.66f, 0.32f));
        ellipse(bx, by + 1.5f, 8, 3.5f, Col(0.96f, 0.76f, 0.42f));
        for (int k = -1; k <= 1; k++) line(bx + k * 3.5f - 1, by - 1, bx + k * 3.5f + 1, by + 3, 1.0f, Col(0.72f, 0.46f, 0.20f));
    }
    // shelf with cupcakes
    rect(cx - 30, base + 46, cx + 30, base + 49, Col(0.52f, 0.34f, 0.20f));
    for (int i = 0; i < 4; i++)
    {
        float px = cx - 22 + i * 15;
        rect(px - 4, base + 49, px + 4, base + 54, Col(0.98f, 0.82f, 0.60f));
        circle(px, base + 56, 5, (i % 2) ? Col(1.0f, 0.62f, 0.72f) : Col(0.98f, 0.95f, 0.88f));
        circle(px, base + 61, 1.6f, Col(0.9f, 0.2f, 0.25f));
    }
}

static void flowerShop(float cx, float base, float pulse)
{
    static const Col pet[] = { Col(1.0f, 0.48f, 0.57f), Col(1.0f, 0.83f, 0.34f), Col(0.82f, 0.64f, 0.96f), Col(0.55f, 0.72f, 1.0f) };
    for (int i = 0; i < 4; i++)
    {
        float px = cx - 27 + i * 18;
        float bounce = pulse > 0 ? std::fabs(std::sin(pulse * 12.0f + i)) * 5.0f : 0.0f;
        float swy = std::sin(g_t * 1.8f + i * 1.3f) * 2.0f * (0.1f + 0.9f * st().worldLife);
        // pot
        tri(px - 6, base + 28, px + 6, base + 28, px + 4, base + 38, Col(0.80f, 0.40f, 0.28f));
        rect(px - 7, base + 36, px + 7, base + 40, Col(0.90f, 0.50f, 0.34f));
        // flower
        float hx = px + swy, hy = base + 52 + bounce;
        float stm[] = { px, base + 40, px + swy * 0.4f, base + 46, hx, hy };
        ribbon(stm, 3, 1.8f, Col(0.26f, 0.55f, 0.28f));
        for (int p = 0; p < 5; p++)
        {
            float a = p * 2 * PI / 5 + i;
            circle(hx + std::cos(a) * 4.5f, hy + std::sin(a) * 4.5f, 3.8f, pet[i]);
        }
        circle(hx, hy, 2.8f, Col(1.0f, 0.82f, 0.28f));
    }
}

void drawMarket()
{
    const State& s = st();
    float b = MARKET_BASE;
    float life = s.marketLife;

    booth(FRUIT_X, b, Col(0.92f, 0.82f, 0.62f), Col(0.92f, 0.38f, 0.32f), Col(1.0f, 0.95f, 0.88f));
    booth(BAKERY_X, b, Col(0.96f, 0.86f, 0.72f), Col(0.38f, 0.60f, 0.86f), Col(1.0f, 0.95f, 0.88f));
    booth(FLOWER_X, b, Col(0.88f, 0.84f, 0.92f), Col(0.60f, 0.45f, 0.80f), Col(1.0f, 0.95f, 0.88f));

    // fruit on the first counter (each hops when clicked; they all bob gently once the market lives)
    for (int i = 0; i < 4; i++)
    {
        float fx = FRUIT_X - 27 + i * 18;
        float hop = g_fruitBounce[i] > 0 ? std::fabs(std::sin(g_fruitBounce[i] * 9.0f)) * 12.0f * (g_fruitBounce[i] / 0.7f) : 0.0f;
        float idle = std::sin(g_t * 2.5f + i) * 1.2f * life;
        ellipse(fx, b + 28, 8, 2.5f, Col(0, 0, 0, 0.18f));
        fruit(i, fx, b + 37 + hop + idle, 7.5f);
    }
    breadAndPastry(BAKERY_X, b, g_bakeryPulse);
    flowerShop(FLOWER_X, b, g_flowerPulse);

    // hanging signs and lanterns
    sign(FRUIT_X, b + 108, "FRUIT", Col(0.98f, 0.88f, 0.60f));
    sign(BAKERY_X, b + 108, "BAKERY", Col(0.98f, 0.88f, 0.60f));
    sign(FLOWER_X, b + 108, "FLOWERS", Col(0.98f, 0.88f, 0.60f));
    lantern(FRUIT_X - BOOTH_HALF - 6, b + 60, life);
    lantern(BAKERY_X - 42, b + 60, life);
    lantern(FLOWER_X - 42, b + 60, life);
    lantern(FLOWER_X + 38, b + 60, life);

    // bunting between the booths (flutters when the village lives)
    for (int i = 0; i < 14; i++)
    {
        float u = i / 13.0f;
        float bx = lerp(FRUIT_X - 40, FLOWER_X + 36, u);
        float by = b + 98 - std::sin(u * PI) * -4 + std::sin(u * PI * 3) * 0 ;
        float fl = std::sin(g_t * 4.0f + i) * 2.0f * (0.1f + 0.9f * s.worldLife);
        Col c = (i % 3 == 0) ? Col(0.95f, 0.45f, 0.40f) : ((i % 3 == 1) ? Col(0.98f, 0.82f, 0.35f) : Col(0.50f, 0.74f, 0.92f));
        tri(bx - 5, by + 2, bx + 5, by + 2, bx + fl * 0.4f, by - 9 + fl * 0.2f, c);
    }

    // the special basket in front of the fruit stall (clue for the fruit puzzle)
    float bx = BASKET_X, by = BASKET_Y;
    bool open = s.puzzleDone[1];
    float shake = g_basketPulse > 0 ? std::sin(g_basketPulse * 30.0f) * 2.0f : 0.0f;
    ellipse(bx + 3, by - 4, 24, 6, Col(0.1f, 0.15f, 0.05f, 0.22f));
    paperShadow(2, -2, 0.22f);
    float bp[] = { bx - 22 + shake, by + 18, bx + 22 + shake, by + 18, bx + 16 + shake, by, bx - 16 + shake, by };
    poly(bp, 4, Col(0.80f, 0.58f, 0.30f));
    noShadow();
    for (int i = 0; i < 5; i++)
        line(bx - 16 + i * 8 + shake, by + 1, bx - 19 + i * 9 + shake, by + 17, 1.2f, Col(0.60f, 0.40f, 0.18f, 0.7f));
    for (int j = 0; j < 3; j++)
        line(bx - 17 + shake, by + 4 + j * 5, bx + 17 + shake, by + 4 + j * 5, 1.2f, Col(0.60f, 0.40f, 0.18f, 0.7f));
    if (open) { fruit(0, bx - 9, by + 22, 6.0f); fruit(2, bx + 8, by + 22, 6.0f); }
    float hp[] = { bx - 17 + shake, by + 18, bx - 8 + shake, by + 36, bx + 8 + shake, by + 36, bx + 17 + shake, by + 18 };
    ribbon(hp, 4, 2.2f, Col(0.60f, 0.40f, 0.18f));
    circle(bx + shake, by + 18, 3.2f, Col(0.88f, 0.28f, 0.30f));                        // ribbon knot
    if (!s.puzzleDone[1] && s.phase == C2_EXPLORATION)                                  // gentle "click me" shimmer
    {
        float k = 0.5f + 0.5f * std::sin(g_t * 3.0f);
        sparkle4(bx + 18, by + 34, 4 + 3 * k, g_t * 2, Col(1, 0.95f, 0.6f, 0.4f + 0.5f * k));
    }
}

// ------------------------------------------------------------
// FOUNTAIN
// ------------------------------------------------------------
void drawFountain()
{
    const State& s = st();
    float x = FOUNT_X, y = FOUNT_Y, f = s.fountainFlow;
    float t = g_t;
    float pulse = g_fountPulse > 0 ? 1.0f + 0.03f * std::sin(g_fountPulse * 25.0f) : 1.0f;

    ellipse(x + 5, y - 8, 104, 24, Col(0.1f, 0.15f, 0.08f, 0.24f));

    // flower ring around the base
    for (int i = 0; i < 14; i++)
    {
        float a = i * 2 * PI / 14;
        float fx = x + std::cos(a) * 104, fy = y - 4 + std::sin(a) * 26;
        if (std::sin(a) > 0.2f) continue;               // only the front arc
        float swy = std::sin(t * 1.7f + i) * 1.5f * (0.1f + 0.9f * s.worldLife);
        line(fx, fy, fx + swy, fy + 9, 1.6f, Col(0.26f, 0.55f, 0.28f));
        static const Col pc[] = { Col(1.0f, 0.48f, 0.57f), Col(1.0f, 0.83f, 0.34f), Col(0.82f, 0.64f, 0.96f), Col(1.0f, 0.95f, 0.86f) };
        for (int p = 0; p < 5; p++)
            circle(fx + swy + std::cos(p * 1.2566f) * 3.3f, fy + 10 + std::sin(p * 1.2566f) * 3.3f, 2.8f, pc[i % 4]);
        circle(fx + swy, fy + 10, 1.8f, Col(1.0f, 0.8f, 0.3f));
    }

    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(pulse, pulse, 1);

    // circular stone base + rim (layered paper)
    paperShadow(3, -4, 0.22f);
    ellipse(0, 0, 96, 25, Col(0.66f, 0.64f, 0.60f));
    noShadow();
    ellipse(0, 6, 96, 22, Col(0.82f, 0.80f, 0.75f));
    for (int i = 0; i < 16; i++)                                              // rim stones
    {
        float a = i * 2 * PI / 16;
        ellipse(std::cos(a) * 88, 7 + std::sin(a) * 19, 9, 4.2f, (i % 2) ? Col(0.74f, 0.72f, 0.67f) : Col(0.80f, 0.78f, 0.72f));
    }
    // basin water: frozen = pale, still, no ripples; flowing = blue with ripples
    Col frozen(0.80f, 0.90f, 0.96f), flowing(0.38f, 0.72f, 0.92f);
    Col water = mix(frozen, flowing, f);
    ellipse(0, 7, 80, 16, water);
    ellipse(0, 9, 66, 11, mix(Col(0.88f, 0.95f, 0.99f), Col(0.50f, 0.80f, 0.96f), f));
    // coins at the bottom
    for (int i = 0; i < 6; i++)
        ellipse(-40 + i * 16 + (i % 2) * 5, 4 + (i % 3) * 2, 3.2f, 1.6f, Col(0.95f, 0.76f, 0.25f, 0.8f));
    if (f < 0.5f)                                                              // ice cracks
        for (int i = 0; i < 4; i++)
            line(-30 + i * 20, 6 + (i % 2) * 4, -18 + i * 20, 10, 1.0f, Col(1, 1, 1, 0.7f * (1 - f * 2)));
    // ripples expand only when water flows
    if (f > 0.05f)
        for (int k = 0; k < 3; k++)
        {
            float u = std::fmod(t * 0.45f + k / 3.0f, 1.0f);
            ring(0, 9, 8 + u * 58, 9.5f + u * 58, Col(1, 1, 1, 0.50f * (1 - u) * f));
        }

    // central pedestal, tiers
    rect(-9, 12, 9, 56, Col(0.78f, 0.76f, 0.71f));
    rect(2, 12, 9, 56, Col(0.66f, 0.64f, 0.60f));
    paperShadow(2, -3, 0.2f);
    ellipse(0, 36, 50, 13, Col(0.70f, 0.68f, 0.63f));
    noShadow();
    ellipse(0, 39, 50, 12, Col(0.84f, 0.82f, 0.77f));
    ellipse(0, 40, 41, 8.5f, mix(frozen, flowing, f));
    rect(-6, 44, 6, 78, Col(0.80f, 0.78f, 0.73f));
    paperShadow(2, -3, 0.2f);
    ellipse(0, 70, 28, 8, Col(0.72f, 0.70f, 0.65f));
    noShadow();
    ellipse(0, 72, 28, 7, Col(0.86f, 0.84f, 0.79f));
    ellipse(0, 73, 22, 4.5f, mix(frozen, flowing, f));
    // decorative statue on top: a little sun-and-gear emblem
    rect(-3, 74, 3, 92, Col(0.78f, 0.76f, 0.71f));
    toothedDisc(0, 100, 10, 8, s.gearSpin * 0.5f * f, 3.5f, Col(0.86f, 0.70f, 0.30f));
    circle(0, 100, 8, Col(0.98f, 0.84f, 0.38f));
    circle(0, 100, 3.5f, Col(0.70f, 0.50f, 0.18f));

    // water: jets + falling sheets (moving when flowing; static frozen droplets otherwise)
    for (int j = 0; j < 4; j++)
    {
        float side = (j % 2) ? 1.0f : -1.0f, reach = (j < 2) ? 34.0f : 20.0f, top = (j < 2) ? 20.0f : 36.0f;
        float baseY = (j < 2) ? 38.0f : 72.0f;
        for (int k = 0; k < 9; k++)
        {
            float u = k / 8.0f;
            float flowU = std::fmod(u + t * 0.55f, 1.0f);
            float uu = f > 0.05f ? lerp(u, flowU, f) : u;
            float px = side * reach * uu;
            float py = baseY + top * 4.0f * uu * (1.0f - uu) - 6 * uu;
            if (f > 0.05f) circle(px, py, 2.0f, Col(0.78f, 0.92f, 1.0f, 0.55f + 0.4f * f));
            else           sparkle4(px, py, 1.9f, 0.7f, Col(0.88f, 0.95f, 1.0f, 0.85f));      // frozen drops
        }
    }
    if (f > 0.05f)
    {
        for (int k = 0; k < 8; k++)
        {
            float u = std::fmod(t * 0.9f + k * 0.125f, 1.0f);
            circle(0, 104 - u * 30 + std::sin(k) * 2, 2.1f, Col(0.80f, 0.94f, 1.0f, 0.8f * f));
        }
        line(-30, 40, -34, 12, 2.0f, Col(0.62f, 0.86f, 1.0f, 0.5f * f));
        line(30, 40, 34, 12, 2.0f, Col(0.62f, 0.86f, 1.0f, 0.5f * f));
        glow(0, 40, 70, Col(0.7f, 0.92f, 1.0f, 0.18f * f));
        for (int k = 0; k < 4; k++)                                              // small highlights
        {
            float tw = std::sin(t * 3.0f + k * 2.0f);
            if (tw > 0.5f) sparkle4(-40 + k * 26, 12 + (k % 2) * 8, 3 + 3 * tw, t, Col(1, 1, 1, (tw - 0.5f) * 1.8f));
        }
    }
    glPopMatrix();
}

// ------------------------------------------------------------
// HOUSES
// ------------------------------------------------------------
void drawHouse(int i)
{
    float hp = g_housePulse[i];
    glPushMatrix();
    glTranslatef(0, std::fabs(std::sin(hp * 8.0f)) * 7.0f * hp, 0);
    struct H { float x, b, w, h; Col wall, roof; int chimney; };
    static const H hs[3] = {
        { 402, 280, 30, 38, Col(0.96f, 0.84f, 0.62f), Col(0.78f, 0.32f, 0.28f), 1 },
        { 612, 282, 32, 42, Col(0.84f, 0.76f, 0.92f), Col(0.38f, 0.42f, 0.70f), -1 },
        { 266, 288, 28, 34, Col(0.78f, 0.90f, 0.78f), Col(0.30f, 0.56f, 0.52f), 1 } };
    const H& h = hs[i];
    float x = h.x, b = h.b;
    ellipse(x + 4, b - 2, h.w + 10, 6, Col(0.15f, 0.22f, 0.10f, 0.2f));

    // chimney with rising smoke
    float cx = x + h.chimney * h.w * 0.5f;
    rect(cx - 5, b + h.h, cx + 5, b + h.h + 36, Col(0.62f, 0.34f, 0.26f));
    rect(cx - 6, b + h.h + 32, cx + 6, b + h.h + 37, Col(0.50f, 0.28f, 0.22f));
    float alive = 0.35f + 0.65f * st().worldLife;
    for (int k = 0; k < 4; k++)
    {
        float u = std::fmod(g_t * 0.28f * (0.5f + alive) + k * 0.25f + i * 0.13f, 1.0f);
        float sx = cx + std::sin(u * 5.0f + k + i) * 6.0f + u * 12.0f;
        glow(sx, b + h.h + 42 + u * 46, 7 + u * 11, Col(0.95f, 0.95f, 0.95f, 0.45f * (1 - u) * alive), false);
    }

    paperShadow(4, -4, 0.2f);
    rect(x - h.w, b, x + h.w, b + h.h, h.wall);
    noShadow();
    rect(x + h.w - 9, b, x + h.w, b + h.h, shade(h.wall, 0.86f));
    rect(x - h.w, b, x + h.w, b + 5, shade(h.wall, 0.78f));                    // foundation
    // timber frame
    line(x - h.w, b + h.h * 0.5f, x + h.w, b + h.h * 0.5f, 1.8f, Col(0.50f, 0.32f, 0.20f, 0.8f));
    // roof (layered, with tile courses and a trim)
    paperShadow(4, -4, 0.22f);
    tri(x - h.w - 8, b + h.h, x + h.w + 8, b + h.h, x, b + h.h + 34, h.roof);
    noShadow();
    tri(x, b + h.h + 34, x + h.w + 8, b + h.h, x + 12, b + h.h, shade(h.roof, 1.16f));
    for (int k = 1; k < 4; k++)
    {
        float yy = b + h.h + k * 7.0f, hw = (h.w + 8) * (1 - k * 7.0f / 34.0f);
        line(x - hw, yy, x + hw, yy, 1.0f, shade(h.roof, 0.7f));
    }
    line(x - h.w - 8, b + h.h, x, b + h.h + 34, 2.0f, Col(0.95f, 0.88f, 0.70f));
    line(x + h.w + 8, b + h.h, x, b + h.h + 34, 2.0f, Col(0.95f, 0.88f, 0.70f));

    // door and window with flower box
    rect(x - 9 - h.chimney * 8, b, x + 9 - h.chimney * 8, b + 24, Col(0.46f, 0.28f, 0.18f));
    dome(x - h.chimney * 8, b + 24, 9, 6, Col(0.46f, 0.28f, 0.18f));
    circle(x + 5 - h.chimney * 8, b + 11, 1.4f, Col(0.95f, 0.78f, 0.30f));
    float wx = x + h.chimney * 15, wy = b + h.h * 0.58f;
    rect(wx - 8, wy - 8, wx + 8, wy + 8, Col(0.55f, 0.80f, 0.94f));
    line(wx, wy - 8, wx, wy + 8, 1.4f, Col(0.52f, 0.34f, 0.22f));
    line(wx - 8, wy, wx + 8, wy, 1.4f, Col(0.52f, 0.34f, 0.22f));
    rect(wx - 10, wy - 10, wx + 10, wy - 8, Col(0.52f, 0.34f, 0.22f));
    rect(wx - 10, wy + 8, wx + 10, wy + 10, Col(0.52f, 0.34f, 0.22f));
    rect(wx - 11, wy - 15, wx + 11, wy - 10, Col(0.66f, 0.44f, 0.26f));        // flower box
    for (int k = 0; k < 4; k++)
    {
        float sw = std::sin(g_t * 1.8f + k + i) * 1.2f * (0.1f + 0.9f * st().worldLife);
        circle(wx - 8 + k * 5.5f + sw, wy - 10, 2.6f, (k % 2) ? Col(1.0f, 0.5f, 0.6f) : Col(1.0f, 0.85f, 0.4f));
    }
    glPopMatrix();
}

// ------------------------------------------------------------
// interaction
// ------------------------------------------------------------
Target hitTest(float x, float y)
{
    float bdx = x - BASKET_X, bdy = y - (BASKET_Y + 16);
    if (bdx * bdx / (26.0f * 26.0f) + bdy * bdy / (24.0f * 24.0f) < 1.0f) return T_BASKET;
    if (inRect(x, y, FRUIT_X - 42, MARKET_BASE, FRUIT_X + 42, MARKET_BASE + 94)) return T_FRUIT_STALL;
    if (inRect(x, y, BAKERY_X - 40, MARKET_BASE, BAKERY_X + 40, MARKET_BASE + 94)) return T_BAKERY;
    if (inRect(x, y, FLOWER_X - 40, MARKET_BASE, FLOWER_X + 38, MARKET_BASE + 94)) return T_FLOWER_SHOP;
    if (inEllipse(x, y, FOUNT_X, FOUNT_Y + 40, 100, 70)) return T_FOUNTAIN;
    if (inRect(x, y, CLOCK_X - 62, CLOCK_BASE - 6, CLOCK_X + 62, CLOCK_BASE + 275)) return T_CLOCK;
    if (inRect(x, y, WIND_X - 48, WIND_BASE, WIND_X + 48, WIND_BASE + 132) ||
        inEllipse(x, y, WIND_X, WIND_HUB_Y, 92, 92)) return T_WINDMILL;
    return T_NONE;
}

const char* label(Target t)
{
    switch (t)
    {
    case T_CLOCK: return "Clock Tower";
    case T_WINDMILL: return "Windmill";
    case T_FRUIT_STALL: return "Fruit stall";
    case T_BAKERY: return "Bakery";
    case T_FLOWER_SHOP: return "Flower shop";
    case T_BASKET: return "Special basket";
    case T_FOUNTAIN: return "Fountain";
    default: return "";
    }
}

void poke(Target t, float x, float y)
{
    switch (t)
    {
    case T_FRUIT_STALL:
    {
        int idx = (int)((x - (FRUIT_X - 36)) / 18.0f);
        if (idx < 0) idx = 0;
        if (idx > 3) idx = 3;
        g_fruitBounce[idx] = 0.7f;
        break;
    }
    case T_BAKERY: g_bakeryPulse = 0.8f; break;
    case T_FLOWER_SHOP: g_flowerPulse = 0.9f; break;
    case T_BASKET: g_basketPulse = 0.5f; break;
    case T_CLOCK: g_clockPulse = 0.5f; break;
    case T_FOUNTAIN: g_fountPulse = 0.5f; break;
    case T_WINDMILL: g_millPulse = 0.6f; break;
    default: break;
    }
    (void)y;
}

void ringBell() { g_bell = 1.0f; }

static const float HX[3] = { 402, 612, 266 }, HB[3] = { 280, 282, 288 }, HW[3] = { 30, 32, 28 }, HH[3] = { 38, 42, 34 };
int houseHit(float x, float y)
{
    for (int i = 0; i < 3; i++)
        if (inRect(x, y, HX[i] - HW[i] - 8, HB[i], HX[i] + HW[i] + 8, HB[i] + HH[i] + 34)) return i;
    return -1;
}
void pokeHouse(int i)
{
    if (i < 0 || i > 2) return;
    g_housePulse[i] = 1.0f;
}
float houseX(int i) { return HX[i]; }
float houseTop(int i) { return HB[i] + HH[i] + 40.0f; }
} // namespace village_obj
