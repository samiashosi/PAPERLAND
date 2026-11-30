// ============================================================
// characters.cpp - Zone 5: the living forest
// ============================================================
#include <GL/freeglut.h>
#include <cmath>
#include <vector>

#include "chapters/chapter1/forest_characters.h"
#include "chapters/chapter1/forest_effects.h"
#include "chapters/chapter1/forest_layout.h"
#include "shared/audio.h"

using namespace pl;

namespace chara
{
// ------------------------------------------------------------
// shared colors
// ------------------------------------------------------------
static const Col FOX(0.95f, 0.52f, 0.18f);
static const Col FOX_D(0.80f, 0.38f, 0.12f);
static const Col CREAM(1.0f, 0.96f, 0.86f);
static const Col DARK(0.22f, 0.12f, 0.08f);

// 0..1 smooth "now and then" pulse for ear flicks (a = running phase)
static float flicker(float a)
{
    float p = (std::sin(a) - 0.88f) / 0.12f;
    if (p < 0.0f) return 0.0f;
    if (p > 1.0f) p = 1.0f;
    return p * p * (3.0f - 2.0f * p);
}

// ------------------------------------------------------------
// THE DEER
// ------------------------------------------------------------
static void deerLeg(float hx, float swingDeg)
{
    glPushMatrix();
    glTranslatef(hx, 58, 0);
    glRotatef(swingDeg, 0, 0, 1);
    rect(-2.8f, -58, 2.8f, 0, Col(0.74f, 0.52f, 0.31f));
    rect(-2.8f, -58, 2.8f, -52, DARK);
    ellipse(0.5f, -57.5f, 4.2f, 2.4f, DARK);
    glPopMatrix();
}

void drawDeer(float x, float y, float s, int dir, float walk, float headDown,
              float lookDeg, float talk)
{
    float t = now();
    ellipse(x, y - 1, 42 * s, 7 * s, Col(0.10f, 0.20f, 0.08f, 0.24f));
    float moving = walk != 0.0f ? 1.0f : 0.0f;
    float bob = moving * std::fabs(std::sin(walk * 2)) * 1.6f + std::sin(t * 1.5f) * 0.5f * (1.0f - moving);   // breathing

    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(dir * s, s, 1);

    Col coat(0.82f, 0.60f, 0.36f), coatD(0.70f, 0.48f, 0.28f);

    // far legs
    deerLeg(-22, std::sin(walk + PI) * 22 * moving);
    deerLeg(22, std::sin(walk) * 22 * moving);

    // tail
    tri(-33, 66 + bob, -45 + std::sin(t * 2.2f) * 1.5f, 78 + bob + flicker(t * 0.6f) * 5.0f, -30, 80 + bob, CREAM);

    // body
    paperShadow(3, -3, 0.2f);
    ellipse(0, 70 + bob, 38, 20, coat);
    noShadow();
    ellipse(2, 61 + bob, 30, 8.5f, CREAM);
    ellipse(-10, 78 + bob, 22, 6, Col(1, 1, 1, 0.13f));
    for (int i = 0; i < 6; i++)
        circle(-24 + i * 9.5f, 76 + (i % 2) * 5 + bob, 2.3f, Col(1, 0.97f, 0.88f, 0.9f));

    // near legs
    deerLeg(-14, std::sin(walk) * 22 * moving);
    deerLeg(29, std::sin(walk + PI) * 22 * moving);

    // neck + head (head rotates from the shoulder)
    float down = clamp01(headDown);
    float theta = -30.0f - 95.0f * down + lookDeg * 0.6f + std::sin(t * 0.9f) * 1.2f;
    float headRot = -10.0f - 50.0f * down + lookDeg * 0.5f - theta;
    glPushMatrix();
    glTranslatef(26, 78 + bob, 0);
    glRotatef(theta, 0, 0, 1);
    float neck[] = { 0, 0, 2, 18, 4, 36 };
    ribbonTaper(neck, 3, 24, 13, coat);
    glTranslatef(4, 36, 0);
    glRotatef(headRot, 0, 0, 1);
    // antlers
    float tw = flicker(t * 0.8f + 0.5f) * 8.0f + std::sin(t * 1.4f) * 1.2f;
    Col ant(0.52f, 0.36f, 0.20f);
    float a1[] = { -3, 8, -8, 22, -4, 36 };
    float a1b[] = { -7, 21, -15, 28 };
    float a2[] = { 5, 8, 9, 23, 6, 38 };
    float a2b[] = { 8, 23, 16, 30 };
    ribbonTaper(a1, 3, 3.6f, 1.6f, ant); ribbonTaper(a1b, 2, 2.6f, 1.2f, ant);
    ribbonTaper(a2, 3, 3.6f, 1.6f, ant); ribbonTaper(a2b, 2, 2.6f, 1.2f, ant);
    // ears
    glPushMatrix(); glTranslatef(-6, 6, 0); glRotatef(40 + tw, 0, 0, 1);
    leafShape(0, 0, 18, 9, 0, coatD); leafShape(2, 0, 13, 5, 0, Col(1.0f, 0.78f, 0.78f)); glPopMatrix();
    glPushMatrix(); glTranslatef(5, 7, 0); glRotatef(-5 - tw, 0, 0, 1);
    leafShape(0, 0, 18, 9, 0, coat); leafShape(2, 0, 13, 5, 0, Col(1.0f, 0.78f, 0.78f)); glPopMatrix();
    paperShadow(2, -2, 0.2f);
    ellipse(0, 0, 13, 10.5f, coat);
    noShadow();
    ellipse(15, -4, 11, 7.5f, Col(0.90f, 0.72f, 0.50f));       // muzzle
    circle(24, -3, 2.8f, DARK);                                  // nose
    float blink = std::fmod(t, 3.7f) > 3.58f ? 0.1f : 1.0f;
    ellipse(5, 3, 2.6f, 3.0f * blink, DARK);
    circle(5.8f, 4.2f, 0.9f * blink, Col(1, 1, 1));
    if (talk > 0.05f)
        ellipse(18, -8.5f, 4.5f, 0.8f + 2.2f * std::fabs(std::sin(t * 12.0f)) * talk, Col(0.35f, 0.10f, 0.08f));
    glPopMatrix();

    glPopMatrix();
}

// ------------------------------------------------------------
// BUTTERFLY / BIRD
// ------------------------------------------------------------
void drawButterflyShape(float x, float y, float s, float flap, const Col& wing)
{
    // flap: -1..1.  Wings fold toward the body (scale x) as they close.
    float f = 0.22f + 0.78f * std::fabs(flap);
    Col wd = shade(wing, 0.80f);
    Col pale = mix(wing, Col(1, 1, 1), 0.55f);
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1);
    for (int side = -1; side <= 1; side += 2)
    {
        glPushMatrix();
        glScalef(side * f, 1, 1);
        paperShadow(1.5f, -1.5f, 0.2f);
        leafShape(1, 1, 17, 15, 38, wing);              // upper wing (large)
        leafShape(1, -1, 12, 11, -48, wd);              // lower wing (small)
        noShadow();
        leafShape(3, 2, 11, 7, 38, pale);               // inner pale band
        circle(10, 7.5f, 2.6f, Col(1, 1, 1, 0.88f));    // wing spots
        circle(7, -7, 1.9f, Col(1, 1, 0.8f, 0.88f));
        circle(5, 3, 1.3f, shade(wing, 0.65f));
        glPopMatrix();
    }
    Col bodyC(0.25f, 0.15f, 0.12f);
    ellipse(0, 0, 1.7f, 7.5f, bodyC);
    circle(0, 7.5f, 1.8f, bodyC);
    float an1[] = { -0.5f, 8.5f, -3.0f, 13.0f, -6.0f, 14.5f };
    float an2[] = { 0.5f, 8.5f, 3.0f, 13.0f, 6.0f, 14.5f };
    ribbonTaper(an1, 3, 0.9f, 0.4f, bodyC);
    ribbonTaper(an2, 3, 0.9f, 0.4f, bodyC);
    circle(-6.0f, 14.5f, 0.9f, bodyC);
    circle(6.0f, 14.5f, 0.9f, bodyC);
    glPopMatrix();
}

void drawBirdShape(float x, float y, float s, int dir, float flap)
{
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(dir * s, s, 1);
    Col body(0.98f, 0.97f, 0.95f), wing(0.55f, 0.68f, 0.92f), wingN(0.40f, 0.55f, 0.88f);
    // body pitches a little with the stroke
    glRotatef(-flap * 4.0f, 0, 0, 1);
    float up = 20.0f + 78.0f * flap;                       // inner wing
    float tipA = up + 34.0f * (-flap) * 0.9f - 6.0f;       // the tip lags behind (bends)
    leafShape(-1, 1, 11, 6, up, shade(wing, 0.85f));                  // far wing, inner
    leafShape(-1 + std::cos(up * PI / 180.0f) * 10, 1 + std::sin(up * PI / 180.0f) * 10, 9, 4.5f, tipA, shade(wingN, 0.9f));
    tri(-6, 1, -15, 4 - flap * 2.0f, -14, -2 - flap * 2.0f, wingN);   // tail
    paperShadow(1.5f, -1.5f, 0.18f);
    ellipse(0, 0, 7, 4.2f, body);
    circle(6, 1.8f, 3.1f, body);
    noShadow();
    tri(8.5f, 2.4f, 12.5f, 1.0f, 8.5f, 0.2f, Col(1.0f, 0.65f, 0.2f));
    circle(6.9f, 2.5f, 0.8f, DARK);
    leafShape(-2, 1, 11, 7.5f, up, wing);                             // near wing, inner
    leafShape(-2 + std::cos(up * PI / 180.0f) * 10, 1 + std::sin(up * PI / 180.0f) * 10, 9, 5, tipA, wingN);
    glPopMatrix();
}

// ------------------------------------------------------------
// forest state
// ------------------------------------------------------------
struct Fox { float x, targetX, y, vy, jump, walk; int dir; bool hasTarget; };
struct Rabbit { float x, y, jump, vy; int dir; int hopsLeft; float hopT, hop; float homeX; };
struct Deer { float x, y; int dir; float lookT, grazeT, nextGraze, walk; };
struct Butterfly { float px, py, cx, cy, ph, speed; Col c; int state; float t, vx, vy;
                   float pt, lean, flapPh; };
struct Bird { float ox, oy, ph, rate, bobAmp, bobFreq; };

static Fox g_fox;
static Rabbit g_rabbit;
static Deer g_deer;
static Butterfly g_bf[3];
static std::vector<Bird> g_birds;
static float g_flockX = 0, g_flockY = 440, g_flockBoost = 0, g_flockSpeed = 24;
static float g_excite = 0.0f;                       // butterflies stirred up by flower clicks (0..EXCITE_MAX)
static float g_attractX = 0, g_attractY = 0, g_attractW = 0;   // where the last flower was clicked
static const float EXCITE_MAX = 2.2f;
static float g_arrive = 0.0f;                       // current arrival amount
static float g_birdAmt = 0.0f, g_bfAmt = 0.0f;

float flickHomeX() { return 190.0f; }

void initCharacters()
{
    g_fox.x = 190; g_fox.targetX = 190; g_fox.y = 150; g_fox.vy = 0; g_fox.jump = 0;
    g_fox.walk = 0; g_fox.dir = 1; g_fox.hasTarget = false;

    g_rabbit.x = 675; g_rabbit.y = 136; g_rabbit.jump = 0; g_rabbit.vy = 0; g_rabbit.dir = -1;
    g_rabbit.hopsLeft = 0; g_rabbit.hopT = 0; g_rabbit.hop = 0; g_rabbit.homeX = 675;

    g_deer.x = 850; g_deer.y = 134; g_deer.dir = -1; g_deer.lookT = 0; g_deer.grazeT = 0;
    g_deer.nextGraze = 6.0f; g_deer.walk = 0;

    static const Col bc[3] = { Col(0.98f, 0.45f, 0.62f), Col(0.62f, 0.45f, 0.95f), Col(1.0f, 0.72f, 0.25f) };
    for (int i = 0; i < 3; i++)
    {
        Butterfly& b = g_bf[i];
        b.cx = 300 + i * 160 + rnd(-30, 30);
        b.cy = 330 + (i % 2) * 40 + rnd(-10, 10);
        b.px = b.cx; b.py = b.cy;
        b.ph = rnd(0, 6.28f); b.speed = rnd(0.7f, 1.1f);
        b.c = bc[i]; b.state = 0; b.t = 0; b.vx = b.vy = 0;
        b.pt = 0.0f; b.lean = 0.0f; b.flapPh = b.ph * 1.7f;
    }

    g_birds.clear();
    static const float off[5][2] = { { 0, 0 }, { -26, 14 }, { -26, -14 }, { -52, 28 }, { -52, -28 } };
    for (int i = 0; i < 5; i++)
    {
        Bird b; b.ox = off[i][0]; b.oy = off[i][1]; b.ph = i * 0.9f;
        b.rate = 0.92f + 0.06f * (float)((i * 3) % 5); b.bobAmp = 2.2f + 0.7f * (float)(i % 3); b.bobFreq = 1.1f + 0.17f * (float)i;
        g_birds.push_back(b);
    }
    g_flockX = layout::L + 150; g_flockY = 452; g_flockBoost = 0; g_flockSpeed = 24;
    g_arrive = 0; g_birdAmt = 0; g_bfAmt = 0;
    g_excite = 0.0f; g_attractW = 0.0f;
}

void updateCharacters(float dt)
{
    float t = now();

    // ---------------- fox ----------------
    Fox& f = g_fox;
    if (f.jump > 0.0f || f.vy > 0.0f)
    {
        f.vy -= 900.0f * dt;
        f.jump += f.vy * dt;
        if (f.hasTarget) f.x += (f.targetX > f.x ? 1 : -1) * 110.0f * dt;
        if (f.jump <= 0.0f) { f.jump = 0.0f; f.vy = 0.0f; }
    }
    else if (f.hasTarget)
    {
        float dx = f.targetX - f.x;
        if (std::fabs(dx) < 3.0f) { f.hasTarget = false; f.walk = 0.0f; }
        else
        {
            f.dir = dx > 0 ? 1 : -1;
            f.x += f.dir * 70.0f * dt;
            f.walk += dt * 9.0f;
        }
    }

    // ---------------- rabbit ----------------
    Rabbit& r = g_rabbit;
    if (r.hopsLeft > 0 || r.jump > 0.0f || r.vy > 0.0f)
    {
        if (r.jump <= 0.0f && r.vy <= 0.0f && r.hopsLeft > 0)
        {
            r.vy = 300.0f; r.hopsLeft--;
            audio::play(audio::SFX_HOP);
        }
        r.vy -= 900.0f * dt;
        r.jump += r.vy * dt;
        r.x += r.dir * 62.0f * dt;
        // stay on the grass right of the pond (the pond rim ends near x = 630)
        if (r.x < 650) { r.x = 650; r.dir = 1; }
        if (r.x > 745) { r.x = 745; r.dir = -1; }
        if (r.jump <= 0.0f) { r.jump = 0.0f; r.vy = 0.0f; r.hop = 1.0f; }
    }
    r.hop *= (1.0f - clamp01(dt * 8.0f));

    // ---------------- deer ----------------
    Deer& d = g_deer;
    if (d.lookT > 0.0f) d.lookT -= dt;
    else
    {
        d.nextGraze -= dt;
        if (d.nextGraze <= 0.0f) { d.grazeT = 3.2f; d.nextGraze = rnd(7.0f, 12.0f); }
    }
    if (d.grazeT > 0.0f) d.grazeT -= dt;

    // ---------------- butterflies ----------------
    // excitement builds with every flower click (up to EXCITE_MAX) and
    // fades back slowly, so the speed-up is smooth and never runaway.
    g_excite = g_excite - dt * 0.18f < 0.0f ? 0.0f : g_excite - dt * 0.18f;
    g_attractW = g_attractW - dt * 0.25f < 0.0f ? 0.0f : g_attractW - dt * 0.25f;
    float speedMul = 1.0f + 0.75f * g_excite;                    // 1.0 .. 2.65
    for (int i = 0; i < 3; i++)
    {
        Butterfly& b = g_bf[i];
        b.t += dt;
        b.pt += dt * speedMul;                                    // path time: speed changes never make it jump
        float tx = b.cx + std::sin(b.pt * 0.6f * b.speed + b.ph) * 85.0f + std::sin(b.pt * 1.7f + b.ph) * 10.0f;
        float ty = b.cy + std::cos(b.pt * 0.9f * b.speed + b.ph * 1.7f) * 32.0f + std::sin(b.pt * 2.6f + b.ph) * 5.0f;
        if (g_attractW > 0.0f)                                    // drift toward the clicked flower
        {
            float w = 0.45f * smooth(clamp01(g_attractW));
            tx += (g_attractX + (i - 1) * 34.0f - tx) * w;
            ty += (g_attractY + 26.0f + i * 9.0f - ty) * w;
        }
        if (b.state == 0)
        {
            float oldX = b.px;
            float k = clamp01(dt * (2.0f + 0.8f * g_excite));
            b.px += (tx - b.px) * k;
            b.py += (ty - b.py) * k;
            float vx = dt > 0.0f ? (b.px - oldX) / dt : 0.0f;
            b.lean += (clampf(vx * 0.35f, -22.0f, 22.0f) - b.lean) * clamp01(dt * 5.0f);
        }
        else if (b.state == 1)                // fleeing
        {
            b.vx += 260.0f * dt; b.vy += 200.0f * dt;
            b.px += b.vx * dt; b.py += b.vy * dt;
            b.lean = -18.0f;
            if (b.px > layout::R + 30 || b.py > layout::T + 30)
            {
                b.state = 2; b.t = 0;
            }
        }
        else                                  // away, then returns from the left
        {
            if (b.t > 3.5f)
            {
                b.state = 0;
                b.px = layout::L - 20; b.py = rnd(300, 420);
            }
        }
        // wing-beat phase accumulates, so flap speed changes stay smooth
        float rate = (b.state == 1 ? 24.0f : 11.0f) * (1.0f + 0.35f * g_excite);
        b.flapPh += dt * rate;
    }

    // ---------------- birds ----------------
    if (g_flockBoost > 0.0f) g_flockBoost -= dt;
    float targetSpeed = g_flockBoost > 0.0f ? 300.0f : 24.0f;
    g_flockSpeed += (targetSpeed - g_flockSpeed) * clamp01(dt * 2.5f);
    g_flockX += g_flockSpeed * dt;
    if (g_flockBoost > 0.0f) g_flockY += 40.0f * dt;
    else g_flockY += (452.0f + std::sin(t * 0.2f) * 30.0f - g_flockY) * clamp01(dt * 0.5f);
    if (g_flockX > layout::R + 90.0f)
    {
        g_flockX = layout::L - 90.0f;
        g_flockY = rnd(430, 500);
        g_flockBoost = 0.0f;
    }
}

// ------------------------------------------------------------
// forest drawing
// ------------------------------------------------------------
void drawBirds(float a)
{
    if (a <= 0.0f) return;
    float t = now();
    float rate = 5.0f + g_flockSpeed * 0.03f;
    for (size_t i = 0; i < g_birds.size(); i++)
    {
        const Bird& b = g_birds[i];
        // an up-stroke is quicker than the down-stroke: skew the wave
        float ph = t * rate * b.rate + b.ph;
        float flap = std::sin(ph + 0.35f * std::sin(ph));
        float bob = std::sin(t * b.bobFreq + b.ph) * b.bobAmp + std::sin(t * 0.37f + b.ph * 2.0f) * 4.0f;
        drawBirdShape(g_flockX + b.ox, g_flockY + b.oy + bob, 1.1f * easeOutBack(a), 1, flap);
    }
}

void drawButterflies(float a)
{
    if (a <= 0.0f) return;
    float t = now();
    for (int i = 0; i < 3; i++)
    {
        const Butterfly& b = g_bf[i];
        if (b.state == 2) continue;
        float hover = std::sin(t * 2.1f + b.ph) * 2.5f;           // gentle floating
        float sc = 1.15f * easeOutBack(a);
        glPushMatrix();
        glTranslatef(b.px, b.py + hover, 0);
        glRotatef(-b.lean, 0, 0, 1);                              // lean into the flight direction
        drawButterflyShape(0, 0, sc, std::sin(b.flapPh), b.c);
        glPopMatrix();
    }
}

void flowerClicked(float x, float y)
{
    g_excite = g_excite + 0.55f > EXCITE_MAX ? EXCITE_MAX : g_excite + 0.55f;
    g_attractX = x; g_attractY = y; g_attractW = 1.0f;
}

void drawGroundCharacters(float a)
{
    if (a <= 0.0f) return;
    float e = easeOutCubic(a);
    float t = now();

    // Fox walks in from the left, the deer from the right, the rabbit hops in.
    float foxOff = (1.0f - e) * -300.0f;
    float deerOff = (1.0f - e) * 260.0f;
    float rabOff = (1.0f - e) * 240.0f;
    bool arriving = a < 0.999f;
    g_arrive = a;

    // back to front: the deer (y 134) / rabbit (136) / fox (150) -> nearest last
    float dwalk = arriving ? t * 7.0f : g_deer.walk;
    float dHead = g_deer.grazeT > 0.0f ? smooth(clamp01(((g_deer.grazeT < 3.2f - g_deer.grazeT) ? g_deer.grazeT : 3.2f - g_deer.grazeT) * 2.0f)) : 0.0f;
    float look = 0.0f;
    if (g_deer.lookT > 0.0f)
    {
        float u = 1.0f - g_deer.lookT / 2.6f;
        look = std::sin(u * PI * 3.0f) * 34.0f;
        dHead = 0.0f;
    }
    glPushMatrix();
    drawDeer(g_deer.x + deerOff, g_deer.y, 1.12f, g_deer.dir, dwalk * (arriving ? 1.0f : 0.0f), dHead, look, 0.0f);
    glPopMatrix();

    float rjump = g_rabbit.jump;
    if (arriving) rjump = std::fabs(std::sin(a * PI * 5.0f)) * 30.0f * (1.0f - a * 0.5f);
    drawPip(g_rabbit.x + rabOff, g_rabbit.y, 1.18f, g_rabbit.dir, g_rabbit.hop, rjump, 0.0f);

    float fwalk = arriving ? t * 9.0f : g_fox.walk;
    drawFlick(g_fox.x + foxOff, g_fox.y, 1.25f, arriving ? 1 : g_fox.dir, fwalk * (arriving ? 1.0f : (g_fox.hasTarget && g_fox.jump <= 0 ? 1.0f : 0.0f)), arriving ? 0.0f : g_fox.jump, 0.0f);
}

// ------------------------------------------------------------
// interaction
// ------------------------------------------------------------
static bool hitFox(float x, float y) { return inEllipse(x, y, g_fox.x + g_fox.dir * 8, g_fox.y + 34 + g_fox.jump, 52, 36); }
static bool hitRabbit(float x, float y) { return inEllipse(x, y, g_rabbit.x + g_rabbit.dir * 6, g_rabbit.y + 42 + g_rabbit.jump, 28, 44); }
static bool hitDeer(float x, float y) { return inEllipse(x, y, g_deer.x - g_deer.dir * 4, g_deer.y + 74, 56, 62); }

bool hover(float x, float y)
{
    if (g_arrive < 0.99f) return false;
    if (hitFox(x, y) || hitRabbit(x, y) || hitDeer(x, y)) return true;
    for (int i = 0; i < 3; i++)
        if (g_bf[i].state != 2 && inEllipse(x, y, g_bf[i].px, g_bf[i].py, 20, 16)) return true;
    for (size_t i = 0; i < g_birds.size(); i++)
        if (inEllipse(x, y, g_flockX + g_birds[i].ox, g_flockY + g_birds[i].oy, 20, 14)) return true;
    return false;
}

bool click(float x, float y)
{
    if (g_arrive < 0.99f) return false;

    // butterflies and birds sit in the air in front of the scenery
    for (int i = 0; i < 3; i++)
    {
        Butterfly& b = g_bf[i];
        if (b.state == 0 && inEllipse(x, y, b.px, b.py, 22, 18))
        {
            b.state = 1; b.vx = 60; b.vy = 40;
            fx::forestParticles().sparkles(b.px, b.py, 10, b.c, 70, 6);
            audio::play(audio::SFX_FLUTTER);
            return true;
        }
    }
    for (size_t i = 0; i < g_birds.size(); i++)
    {
        if (inEllipse(x, y, g_flockX + g_birds[i].ox, g_flockY + g_birds[i].oy, 22, 16))
        {
            g_flockBoost = 3.0f;
            audio::play(audio::SFX_FLAP);
            return true;
        }
    }

    if (hitFox(x, y))
    {
        float nx;
        int guard = 0;
        do { nx = rnd(110, 340); guard++; } while (std::fabs(nx - g_fox.x) < 80 && guard < 20);
        g_fox.targetX = nx; g_fox.hasTarget = true;
        g_fox.dir = nx > g_fox.x ? 1 : -1;
        g_fox.vy = 330.0f; g_fox.jump = 0.01f;
        fx::forestParticles().sparkles(g_fox.x, g_fox.y + 10, 8, Col(1.0f, 0.75f, 0.4f), 60, 6);
        audio::play(audio::SFX_YIP);
        return true;
    }
    if (hitRabbit(x, y))
    {
        if (g_rabbit.hopsLeft == 0 && g_rabbit.jump <= 0.0f)
        {
            g_rabbit.hopsLeft = 3;
            g_rabbit.dir = (g_rabbit.x > 700) ? -1 : 1;
        }
        return true;
    }
    if (hitDeer(x, y))
    {
        g_deer.lookT = 2.6f;
        g_deer.grazeT = 0.0f;
        fx::forestParticles().sparkles(g_deer.x, g_deer.y + 110, 6, Col(1.0f, 0.95f, 0.7f), 50, 5);
        audio::play(audio::SFX_SPARKLE);
        return true;
    }
    return false;
}

} // namespace chara
