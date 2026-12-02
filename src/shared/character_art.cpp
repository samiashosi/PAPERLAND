// ============================================================
// character_art.cpp - Flick the fox and Pip the rabbit.
// Shared by every chapter so the heroes look identical everywhere.
// ============================================================
#include <GL/freeglut.h>
#include <cmath>

#include "shared/character_art.h"

using namespace pl;

namespace chara
{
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
// FLICK THE FOX
// ------------------------------------------------------------
static void foxLeg(float hx, float swingDeg, bool isFar)
{
    glPushMatrix();
    glTranslatef(hx, 19, 0);
    glRotatef(swingDeg, 0, 0, 1);
    Col leg = isFar ? FOX_D : FOX;
    rect(-3.2f, -19, 3.2f, 0, leg);
    rect(-3.2f, -19, 3.2f, -10, isFar ? Col(0.28f, 0.16f, 0.10f) : DARK);   // dark sock
    ellipse(1.2f, -18.5f, 5.2f, 2.6f, isFar ? Col(0.28f, 0.16f, 0.10f) : DARK);
    glPopMatrix();
}

void drawFlick(float x, float y, float s, int dir, float walk, float jump, float talk)
{
    float t = now();
    // ground shadow
    float sh = clamp01(1.0f - jump / 160.0f);
    ellipse(x, y - 1, 36 * s * (0.5f + 0.5f * sh), 6 * s, Col(0.10f, 0.20f, 0.08f, 0.22f * sh + 0.05f));

    float moving = walk != 0.0f ? 1.0f : 0.0f;
    float bob = moving * std::fabs(std::sin(walk * 2.0f)) * 2.5f;
    float breath = std::sin(t * 1.9f) * (1.0f - 0.6f * moving);     // gentle breathing

    glPushMatrix();
    glTranslatef(x, y + jump, 0);
    glScalef(dir * s, s, 1);

    // tail (behind the body): chain of fluffy circles + white tip
    float wag = std::sin(t * (moving ? 7.0f : 2.6f)) * (moving ? 7.0f : 10.0f) + std::sin(t * 1.1f + 1.0f) * 3.5f + (jump > 2 ? 18.0f : 0.0f);
    glPushMatrix();
    glTranslatef(-26, 26 + bob, 0);
    glRotatef(wag, 0, 0, 1);
    paperShadow(2, -2, 0.2f);
    for (int i = 0; i < 7; i++)
    {
        float u = i / 6.0f;
        float tx = -u * 38.0f, ty = u * 30.0f + std::sin(u * PI) * 6.0f;
        float r = 7.0f + 10.5f * std::sin(clamp01(u * 1.05f) * PI * 0.9f) + 2.0f;
        circle(tx, ty, r, u > 0.74f ? CREAM : (u > 0.45f ? FOX : FOX_D));
    }
    noShadow();
    glPopMatrix();

    // far legs
    float ph = walk;
    foxLeg(-17, std::sin(ph + PI) * 28 * moving - jump * 0.2f, true);
    foxLeg(15, std::sin(ph) * 28 * moving + jump * 0.25f, true);

    // body
    paperShadow(3, -3, 0.22f);
    ellipse(0, 28 + bob + breath * 0.4f, 31, 15.5f + breath * 0.7f, FOX);
    noShadow();
    ellipse(2, 19 + bob, 24, 7, CREAM);
    ellipse(-8, 36 + bob, 17, 6, Col(1, 1, 1, 0.13f));
    ellipse(22, 25 + bob, 10 + breath * 0.3f, 11 + breath * 0.6f, CREAM);   // white chest

    // near legs
    foxLeg(-9, std::sin(ph) * 28 * moving - jump * 0.2f, false);
    foxLeg(23, std::sin(ph + PI) * 28 * moving + jump * 0.25f, false);

    // head
    float headTilt = std::sin(t * 1.3f) * 2.5f + std::sin(t * 0.55f + 0.7f) * 2.0f + talk * std::sin(t * 13.0f) * 3.5f - (jump > 2 ? 8.0f : 0.0f);
    glPushMatrix();
    glTranslatef(36, 44 + bob + breath * 0.5f + std::sin(t * 0.8f) * 0.8f, 0);
    glRotatef(headTilt, 0, 0, 1);
    // ears
    float twitch = flicker(t * 0.9f) * 8.0f;
    tri(-11, 8, -3 - twitch * 0.25f, 29 - twitch * 0.5f, 6, 11, FOX_D);
    tri(-8, 10, -3, 22, 2, 11, Col(0.30f, 0.17f, 0.10f));
    tri(2, 9, 12, 29, 15, 7, FOX);
    tri(5, 10, 11, 22, 13, 9, Col(0.36f, 0.20f, 0.12f));
    paperShadow(2, -2, 0.2f);
    ellipse(0, 0, 16, 13.5f, FOX);
    noShadow();
    // white cheeks
    float ch[] = { -9, -4, 8, -11, 22, -9, 12, -2, -2, 1 };
    poly(ch, 5, CREAM);
    // snout
    tri(8, 8, 8, -9, 33, -3, FOX);
    tri(8, -9, 33, -3, 14, -5, CREAM);
    circle(33, -3, 3.0f, DARK);
    // eye with blink
    float blink = std::fmod(t, 4.3f) > 4.15f ? 0.12f : 1.0f;
    ellipse(11, 4, 2.7f, 3.0f * blink, DARK);
    circle(11.8f, 5.2f, 0.9f * blink, Col(1, 1, 1));
    // mouth when talking
    if (talk > 0.05f)
    {
        float open = std::fabs(std::sin(t * 13.0f)) * talk;
        ellipse(21, -6.5f, 5.0f, 1.0f + 3.0f * open, Col(0.35f, 0.10f, 0.08f));
    }
    else line(16, -6.2f, 25, -6.0f, 1.0f, Col(0.35f, 0.15f, 0.10f, 0.7f));
    glPopMatrix();

    glPopMatrix();
}

// ------------------------------------------------------------
// PIP THE RABBIT
// ------------------------------------------------------------
void drawPip(float x, float y, float s, int dir, float hop, float jump, float talk)
{
    float t = now();
    float sh = clamp01(1.0f - jump / 90.0f);
    ellipse(x, y - 1, 24 * s * (0.55f + 0.45f * sh), 5 * s, Col(0.10f, 0.20f, 0.08f, 0.22f * sh + 0.05f));

    // squash on landing / stretch in the air
    float breathR = std::sin(t * 2.4f) * 0.012f;                       // gentle breathing
    float stretch = (jump > 3 ? 1.12f : 1.0f - 0.10f * hop) * (1.0f - breathR);
    float squash = (jump > 3 ? 0.90f : 1.0f + 0.10f * hop) * (1.0f + breathR);

    Col fur(0.97f, 0.95f, 0.92f), furD(0.84f, 0.80f, 0.78f), pink(1.0f, 0.70f, 0.78f);

    glPushMatrix();
    glTranslatef(x, y + jump, 0);
    glScalef(dir * s * squash, s * stretch, 1);

    // tail
    circle(-19, 17, 7.5f, Col(1, 1, 1));
    // hind foot + haunch
    paperShadow(2, -2, 0.2f);
    ellipse(-5, 18, 17, 15, fur);
    noShadow();
    ellipse(-8, 21, 11, 9, furD);
    ellipse(3, 3.5f, 14, 5, jump > 3 ? furD : fur);
    // front paws
    ellipse(14, 4, 5, 3.4f, fur);
    // body front
    paperShadow(2, -2, 0.2f);
    ellipse(8, 22, 14, 17, fur);
    noShadow();
    ellipse(11, 16, 8, 9, Col(1.0f, 0.98f, 0.95f));

    // head
    float bob = std::sin(t * 2.0f) * 0.8f + std::sin(t * 0.7f) * 0.5f;
    glPushMatrix();
    glTranslatef(15, 40 + bob, 0);
    glRotatef(std::sin(t * 0.6f + 1.3f) * 2.5f, 0, 0, 1);
    glRotatef(talk * std::sin(t * 14.0f) * 3.0f, 0, 0, 1);
    // ears: long, with a lazy flick
    float flick = flicker(t * 1.1f + 0.4f) * 14.0f;
    float earSway = std::sin(t * 1.3f) * 2.0f;
    glPushMatrix(); glTranslatef(-3, 8, 0); glRotatef(18 - 4 + flick + earSway, 0, 0, 1);
    ellipse(0, 18, 5.2f, 19, furD);
    ellipse(0, 18, 3.0f, 15, pink);
    glPopMatrix();
    glPushMatrix(); glTranslatef(5, 9, 0); glRotatef(-12 + flick * 0.5f - earSway * 0.7f, 0, 0, 1);
    ellipse(0, 18, 5.2f, 19, fur);
    ellipse(0, 18, 3.0f, 15, pink);
    glPopMatrix();
    paperShadow(2, -2, 0.2f);
    circle(0, 0, 12.5f, fur);
    noShadow();
    // cheeks + muzzle
    circle(4, -5, 6.5f, Col(1, 0.99f, 0.97f));
    circle(-4, -2, 3.2f, Col(1.0f, 0.78f, 0.82f, 0.7f));
    // nose twitch
    float nz = 1.0f + 0.25f * std::sin(t * 9.0f);
    tri(10, -1, 15.5f, 0.5f, 11, 2.5f * nz, pink);
    float blink = std::fmod(t, 5.1f) > 4.95f ? 0.1f : 1.0f;
    ellipse(6.5f, 4.5f, 2.2f, 2.8f * blink, DARK);
    circle(7.2f, 5.6f, 0.8f * blink, Col(1, 1, 1));
    // whiskers
    line(11, -1, 22, 2, 0.9f, Col(0.5f, 0.45f, 0.45f, 0.7f));
    line(11, -2.5f, 22, -3.5f, 0.9f, Col(0.5f, 0.45f, 0.45f, 0.7f));
    if (talk > 0.05f)
        ellipse(12, -6, 2.2f, 0.8f + 2.0f * std::fabs(std::sin(t * 14.0f)) * talk, Col(0.55f, 0.2f, 0.25f));
    glPopMatrix();

    glPopMatrix();
}


// ------------------------------------------------------------
// TOCK THE MOUSE (same design as Chapter 2).  walk = walk-cycle
// phase, wave = raised-arm angle (deg), look = ear/head perk 0..1
// ------------------------------------------------------------
static void tockEyes(float x, float y, float gap, float r, float t)
{
    bool blink = std::fmod(t, 3.6f) > 3.45f;
    Col d(0.15f, 0.08f, 0.05f);
    if (blink)
    {
        line(x - gap - r, y, x - gap + r, y, 1.3f, d);
        line(x + gap - r, y, x + gap + r, y, 1.3f, d);
    }
    else
    {
        circle(x - gap, y, r, d); circle(x + gap, y, r, d);
        circle(x - gap + r * 0.3f, y + r * 0.35f, r * 0.35f, Col(1, 1, 1));
        circle(x + gap + r * 0.3f, y + r * 0.35f, r * 0.35f, Col(1, 1, 1));
    }
}

void drawTock(float x, float y, float s, int dir, float walk, float jump, float talk, float wave, float look)
{
    float t = now();
    float breath = std::sin(t * 2.0f) * 0.6f;
    float sw = walk != 0.0f ? std::sin(walk) : 0.0f;
    glPushMatrix();
    glTranslatef(x, y + jump, 0);
    glScalef((float)dir * s, s, 1);
    Col fur(0.74f, 0.72f, 0.78f), furD(0.60f, 0.58f, 0.66f), pink(1.0f, 0.74f, 0.80f), vest(0.28f, 0.52f, 0.72f), brass(0.88f, 0.66f, 0.24f);
    ellipse(2, 0, 20, 4.5f, Col(0, 0, 0, 0.2f));
    float tl[] = { -10, 14, -22, 10 + std::sin(t * 2.5f) * 3, -30, 20 + std::sin(t * 2.0f) * 4, -26, 30 };
    ribbonTaper(tl, 4, 3.0f, 1.0f, pink);
    // legs swing while walking
    glPushMatrix(); glTranslatef(-5, 11, 0); glRotatef(sw * 22.0f, 0, 0, 1); rect(-2.5f, -11, 2.5f, 0, furD); ellipse(0, -10, 6, 3, Col(0.40f, 0.28f, 0.20f)); glPopMatrix();
    glPushMatrix(); glTranslatef(5, 11, 0); glRotatef(-sw * 22.0f, 0, 0, 1); rect(-2.5f, -11, 2.5f, 0, furD); ellipse(0, -10, 6, 3, Col(0.40f, 0.28f, 0.20f)); glPopMatrix();
    paperShadow(1.5f, -1.5f, 0.2f);
    roundRect(-11, 9, 11, 33 + breath, 6, fur);
    noShadow();
    roundRect(-11, 9, 11, 24, 5, vest);
    rect(-8, 22, -5, 33, vest); rect(5, 22, 8, 33, vest);
    circle(-6.5f, 24, 1.6f, brass); circle(6.5f, 24, 1.6f, brass);
    rect(-11, 14, 11, 17, Col(0.45f, 0.30f, 0.18f));
    rect(6, 10, 10, 17, brass);
    ellipse(-12, 24, 3.5f, 7, fur);
    glPushMatrix(); glTranslatef(12, 28, 0); glRotatef(-wave, 0, 0, 1); ellipse(2, -2, 3.5f, 7, fur); glPopMatrix();
    float hy = 42 + breath + 1.5f * look;
    float ear = std::sin(t * 3.0f) * 2.0f * look + (std::fmod(t, 4.0f) > 3.8f ? 3.0f : 0.0f);   // ear twitch
    circle(-9, hy + 9 + ear * 0.3f, 8.5f, fur); circle(9, hy + 9 - ear * 0.3f, 8.5f, fur);
    circle(-9, hy + 9 + ear * 0.3f, 5.2f, pink); circle(9, hy + 9 - ear * 0.3f, 5.2f, pink);
    circle(0, hy, 11.5f, fur);
    ellipse(2, hy - 4, 6.5f, 4.5f, Col(0.92f, 0.88f, 0.90f));
    circle(6.8f, hy - 2, 1.8f, pink);
    tockEyes(0, hy + 2, 4.0f, 1.5f, t + 1.3f);
    if (talk > 0.15f) ellipse(1.5f, hy - 6.5f, 2.4f, 1.0f + 2.0f * talk, Col(0.55f, 0.15f, 0.15f));
    else line(-0.7f, hy - 6.5f, 3.7f, hy - 7.1f, 1.1f, Col(0.40f, 0.18f, 0.14f));
    rect(0.2f, hy - 9.5f, 2.2f, hy - 7.5f, Col(1, 1, 1));
    ring(-4.5f, hy + 9.5f, 3.0f, 4.6f, brass); ring(4.5f, hy + 9.5f, 3.0f, 4.6f, brass);
    circle(-4.5f, hy + 9.5f, 3.0f, Col(0.70f, 0.88f, 0.96f, 0.8f)); circle(4.5f, hy + 9.5f, 3.0f, Col(0.70f, 0.88f, 0.96f, 0.8f));
    line(-11, hy + 9, 11, hy + 9, 1.4f, Col(0.40f, 0.28f, 0.18f));
    line(5, hy - 4, 14, hy - 3, 0.8f, Col(0.4f, 0.36f, 0.4f)); line(5, hy - 5, 14, hy - 7, 0.8f, Col(0.4f, 0.36f, 0.4f));
    glPopMatrix();
}
} // namespace chara
