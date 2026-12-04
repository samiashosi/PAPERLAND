#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>
#include <string>

#include "chapters/chapter2/village_characters.h"
#include "chapters/chapter3/castle_characters.h"
#include "chapters/chapter3/castle_effects.h"
#include "chapters/chapter3/castle_finale.h"
#include "shared/audio.h"
#include "shared/character_art.h"
#include "shared/paper.h"

using namespace pl;

namespace castle_end
{
enum Who { W_FLICK, W_PIP, W_TOCK, W_DRAGON, W_OWL, W_COUNT };

struct Actor
{
    float x, y, s;
    int   dir;
    float jt;                 // time since the jump began (< 0 = not jumping)
    float jtLen;
    float wave;               // seconds of waving left
    float bubT; const char* bub;
    float delay;              // entrance
    int   lines;              // how many bubble lines it has said
};
static Actor g_a[W_COUNT];
static float g_t = 0, g_auto = 2.0f, g_waveT = 6.0f, g_cheerT = 0.0f, g_enter = 0.0f;
static bool  g_dragonUp = false;
static float g_starTalk = 0.0f, g_dsp = 0.0f;
static int   g_clicks = 0;

static const float GROUND = 168.0f;
static const float BX1 = 300, BX2 = 450, BY1 = 28, BY2 = 66;         // CHEER!
static const float CX1 = 480, CX2 = 700, CY1 = 28, CY2 = 66;         // CLOSE THE BOOK
static const float STX = 868, STY = 505;                              // the tiny forgotten star

static const char* LINES[W_COUNT][4] = {
    { "We did it!", "Brave hearts forever!", "Who's ready for the next adventure?", "That was NOT a normal Tuesday!" },
    { "Best adventure EVER!", "Do castles come with snacks?", "My ears are still tingling!", "I knew it was a friendly story all along!" },
    { "Fascinating AND fun!", "I calculated a 100% celebration.", "Gears, mirrors, dragons - perfect!", "Hmm... about that little star..." },
    { "Every story needs a keeper!", "I was its storyteller all along.", "Careful, I might sparkle!", "Thank you for finding my story." },
    { "Splendid! Simply splendid!", "Hoo would have guessed?", "A fine ending to a fine tale.", "Wisdom says: celebrate!" } };
static const char* NAMES[W_COUNT] = { "Flick the Fox", "Pip the Rabbit", "Tock the Mouse", "Ember the Friendly Dragon", "Professor Owl" };

void begin()
{
    static const float xs[W_COUNT] = { 230, 345, 450, 650, 800 };
    for (int i = 0; i < W_COUNT; i++)
    {
        Actor& a = g_a[i];
        a.x = xs[i]; a.y = GROUND + (i == W_DRAGON ? 74.0f : 0.0f) - (i == W_OWL ? 2.0f : 0.0f);
        a.s = (i == W_FLICK || i == W_PIP) ? 1.3f : (i == W_TOCK ? 1.35f : (i == W_OWL ? 1.25f : 0.9f));
        a.dir = i >= W_DRAGON ? -1 : 1;
        if (i == W_FLICK) a.dir = 1;
        a.jt = -1; a.jtLen = 0.8f; a.wave = 0; a.bubT = 0; a.bub = 0; a.delay = 0.25f * i; a.lines = 0;
    }
    g_t = 0; g_auto = 2.5f; g_waveT = 6.0f; g_cheerT = 0; g_enter = 0; g_dragonUp = false; g_starTalk = 0; g_dsp = 0; g_clicks = 0;
}

static void say(int i, const char* t, float secs = 2.6f) { g_a[i].bub = t; g_a[i].bubT = secs; }
static void sayNext(int i) { Actor& a = g_a[i]; say(i, LINES[i][a.lines++ % 4]); }
static void jump(int i, float len = 0.9f) { g_a[i].jt = 0; g_a[i].jtLen = len; }


void cheerAll()
{
    for (int i = 0; i < W_COUNT; i++) { g_a[i].jt = -0.12f * i; g_a[i].jtLen = 0.9f; g_a[i].wave = 2.5f; sayNext(i); }
    g_cheerT = 2.5f;
    castle_fx::confetti(500, 480, 70);
    castle_fx::confetti(250, 420, 30); castle_fx::confetti(760, 420, 30);
    castle_fx::sparkleBurst(500, 330, 24, true);
    g_dsp = 2.5f;
    audio::play(audio::SFX_CELEBRATE);
}

void update(float dt, float pageAlpha)
{
    g_t += dt;
    if (pageAlpha < 0.5f) return;
    g_enter += dt;
    if (!g_dragonUp && g_enter > 0.9f)
    {
        g_dragonUp = true;
        castle_chara::dragonAppear(g_a[W_DRAGON].x, g_a[W_DRAGON].y + 40, -1, 0.85f, false);
        castle_chara::dragonFace(-1);
        castle_chara::dragonSmile(1000.0f);
    }
    if (g_dragonUp) castle_chara::dragonMove(g_a[W_DRAGON].x, g_a[W_DRAGON].y + 40 + std::sin(g_t * 1.8f) * 8.0f);

    for (int i = 0; i < W_COUNT; i++)
    {
        Actor& a = g_a[i];
        if (a.jt > -5.0f) { a.jt += dt; if (a.jt > a.jtLen) a.jt = -1; }
        if (a.wave > 0) a.wave -= dt;
        if (a.bubT > 0) a.bubT -= dt;
    }
    if (g_cheerT > 0) g_cheerT -= dt;
    if (g_dsp > 0) g_dsp -= dt;
    if (g_dragonUp) castle_chara::dragonSpread(g_dsp > 0);
    if (g_starTalk > 0) g_starTalk -= dt;

    // the cast keeps celebrating on its own: now and then somebody hops, waves or cheers
    g_auto -= dt;
    if (g_auto <= 0 && g_enter > 2.0f)
    {
        g_auto = 1.6f + rnd() * 1.6f;
        int i = rndi(W_COUNT);
        jump(i, 0.8f);
        if (rnd() < 0.5f) g_a[i].wave = 1.8f;
        if (rnd() < 0.45f) sayNext(i);
    }
    g_waveT -= dt;
    if (g_waveT <= 0 && g_enter > 2.0f)                    // a wave of jumping along the row
    {
        g_waveT = 9.0f;
        for (int i = 0; i < W_COUNT; i++) { g_a[i].jt = -0.16f * i; g_a[i].jtLen = 0.8f; }
        castle_fx::sparkleBurst(500, 300, 14, true);
    }
}

static float jumpH(const Actor& a)
{
    if (a.jt < 0) return 0.0f;
    float k = a.jt / a.jtLen;
    return std::fabs(std::sin(k * 2.0f * PI)) * 46.0f * (1.0f - 0.35f * k);          // two happy bounces
}

static void bubble(float x, float y, const char* t, float a)
{
    float w = (float)textWidth(t, GLUT_BITMAP_HELVETICA_12) + 22;
    paperShadow(2, -2, 0.2f);
    panel(x - w / 2, y, x + w / 2, y + 28, Col(1.0f, 0.98f, 0.9f, a), Col(0.62f, 0.42f, 0.22f, a));
    noShadow();
    tri(x - 6, y + 1, x + 6, y + 1, x, y - 9, Col(1.0f, 0.98f, 0.9f, a));
    textCentered(x, y + 9, t, GLUT_BITMAP_HELVETICA_12, Col(0.35f, 0.20f, 0.10f, a));
}

static void drawBunting(float a)
{
    float pts[2 * 17];
    for (int i = 0; i < 17; i++) { float x = i * 62.5f; pts[i * 2] = x; pts[i * 2 + 1] = 612 - std::sin(i / 16.0f * PI) * 26.0f; }
    ribbon(pts, 17, 2.5f, Col(0.45f, 0.30f, 0.20f, a));
    static const Col fc[5] = { Col(0.92f, 0.38f, 0.45f), Col(0.98f, 0.78f, 0.28f), Col(0.40f, 0.72f, 0.88f), Col(0.62f, 0.78f, 0.38f), Col(0.78f, 0.52f, 0.88f) };
    for (int i = 0; i < 16; i++)
    {
        float x = (pts[i * 2] + pts[i * 2 + 2]) / 2, y = (pts[i * 2 + 1] + pts[i * 2 + 3]) / 2;
        float sw = std::sin(g_t * 2.2f + i * 0.7f) * 3.0f;
        Col c = fc[i % 5]; c.a = a;
        tri(x - 14, y, x + 14, y, x + sw, y - 34, c);
    }
}

static void drawGround(float a)
{
    rectGrad(0, 0, 1000, GROUND, Col(0.40f, 0.62f, 0.34f, a), Col(0.55f, 0.76f, 0.40f, a));
    for (int i = 0; i < 9; i++)
        dome(i * 130 - 20, GROUND - 6, 110, 20 + (i * 7) % 14, Col(0.52f + 0.02f * (i % 3), 0.74f, 0.38f, a));
    rect(0, GROUND - 8, 1000, GROUND - 4, Col(0.50f, 0.72f, 0.36f, a));
    for (int i = 0; i < 26; i++)                                     // flowers
    {
        float x = 20 + i * 38.0f + (i % 3) * 7, y = 20 + (i * 53) % 120;
        if (y > GROUND - 14) y = GROUND - 14;
        float sw = std::sin(g_t * 1.8f + i) * 2.0f;
        line(x, y, x + sw, y + 14, 2, Col(0.30f, 0.52f, 0.28f, a));
        Col pc = (i % 4 == 0) ? Col(1.0f, 0.55f, 0.65f, a) : (i % 4 == 1) ? Col(1.0f, 0.85f, 0.35f, a) : (i % 4 == 2) ? Col(0.65f, 0.75f, 1.0f, a) : Col(1.0f, 1.0f, 1.0f, a);
        for (int p = 0; p < 5; p++) { float an = p * 1.2566f + g_t * 0.5f; circle(x + sw + std::cos(an) * 4.5f, y + 14 + std::sin(an) * 4.5f, 3.2f, pc); }
        circle(x + sw, y + 14, 2.4f, Col(1.0f, 0.9f, 0.4f, a));
    }
}

static void drawStar(float a)
{
    float tw = 0.7f + 0.3f * std::sin(g_t * 3.0f);
    glow(STX, STY, 56, Col(1.0f, 0.93f, 0.55f, 0.45f * a * tw));
    star(STX, STY, 13, 5.5f, 5, g_t * 25, Col(1.0f, 0.92f, 0.42f, a));
    sparkle4(STX, STY, 22 * tw, g_t * 20, Col(1, 1, 1, 0.8f * a));
}

static void drawButton(float x1, float y1, float x2, float y2, const char* t, bool hv, const Col& base, float a)
{
    paperShadow(3, -3, 0.25f * a);
    panel(x1, y1, x2, y2, shade(base, hv ? 1.25f : 1.0f), Col(0.95f, 0.80f, 0.45f, a));
    noShadow();
    textCentered((x1 + x2) / 2, y1 + 13, t, GLUT_BITMAP_HELVETICA_18, Col(1.0f, 0.93f, 0.72f, a));
}

void draw(float a)
{
    if (a < 0.01f) return;
    // the page itself: cream paper with a printed border
    rect(0, 0, 1000, 650, Col(0.99f, 0.95f, 0.84f, a));
    rect(22, 22, 978, 628, Col(0.80f, 0.60f, 0.32f, a * 0.8f));
    rect(26, 26, 974, 624, Col(0.995f, 0.96f, 0.86f, a));
    // a soft sunburst behind the title
    glow(500, 470, 330, Col(1.0f, 0.88f, 0.5f, 0.35f * a));
    for (int i = 0; i < 14; i++)
    {
        float an = i * 0.4488f + g_t * 0.05f;
        tri(500, 470, 500 + std::cos(an) * 520, 470 + std::sin(an) * 520, 500 + std::cos(an + 0.12f) * 520, 470 + std::sin(an + 0.12f) * 520, Col(1.0f, 0.9f, 0.55f, 0.07f * a));
    }
    drawBunting(a);

    float te = clamp01((g_enter - 0.2f) / 1.2f);
    float ty = 535 + (1 - easeOutBack(te)) * 40.0f;
    textCentered(500, ty, "PAPERLAND", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.42f, 0.22f, 0.12f, a * te));
    textCentered(500, ty - 38, "The End... or is it?", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.55f, 0.30f, 0.14f, a * te));
    line(360, ty - 52, 640, ty - 52, 2, Col(0.78f, 0.55f, 0.20f, a * te));
    star(340, ty - 52, 7, 3, 5, g_t * 40, Col(0.95f, 0.72f, 0.25f, a * te));
    star(660, ty - 52, 7, 3, 5, -g_t * 40, Col(0.95f, 0.72f, 0.25f, a * te));
    textCentered(500, 112, "Click the heroes to make them cheer!", GLUT_BITMAP_HELVETICA_12, Col(0.20f, 0.35f, 0.15f, a * te));

    drawStar(a * te);
    if (g_starTalk > 0) bubble(STX - 30, STY + 34, "A tiny forgotten star...", clamp01(g_starTalk));

    drawGround(a);

    // the cast, back to front (dragon hovers behind the others)
    if (g_dragonUp) castle_chara::drawDragon();
    for (int i = 0; i < W_COUNT; i++)
    {
        if (i == W_DRAGON) continue;
        Actor& ac = g_a[i];
        float in = clamp01((g_enter - ac.delay) / 0.7f);
        if (in <= 0) continue;
        float rise = (1.0f - easeOutBack(in)) * -150.0f;           // each hops up into the page
        float jh = jumpH(ac);
        float cheer = g_cheerT > 0 ? 1.0f : 0.0f;
        float idleBob = std::fabs(std::sin(g_t * 2.4f + i)) * 3.0f * (1.0f - cheer * 0.0f);
        float j = jh + idleBob;
        float yy = ac.y + rise;
        ellipse(ac.x, ac.y - 4, 28 * ac.s * (1.0f - clamp01(jh / 90.0f) * 0.4f), 6, Col(0.15f, 0.30f, 0.12f, 0.28f * a));
        float talk = ac.bubT > 0 ? 0.5f + 0.5f * std::sin(g_t * 14) : 0.0f;
        bool waving = ac.wave > 0;
        if (i == W_FLICK) chara::drawFlick(ac.x, yy, ac.s, ac.dir, 0, j + (waving ? std::fabs(std::sin(g_t * 8)) * 5.0f : 0), talk);
        else if (i == W_PIP) chara::drawPip(ac.x, yy, ac.s, ac.dir, waving ? std::fabs(std::sin(g_t * 8)) : 0.0f, j, talk);
        else if (i == W_TOCK) chara::drawTock(ac.x, yy, ac.s, ac.dir, 0, j, talk, (waving || g_cheerT > 0) ? 115.0f + std::sin(g_t * 11) * 18.0f : 0.0f, 1.0f);
        else if (i == W_OWL) village_chara::drawOwlAt(ac.x, yy, ac.s, ac.dir, j, waving || jh > 0, g_t);
    }
    for (int i = 0; i < W_COUNT; i++)
    {
        Actor& ac = g_a[i];
        if (ac.bubT > 0 && ac.bub && g_enter > ac.delay + 0.8f)
        {
            float top = (i == W_DRAGON ? ac.y + 40 + 120.0f : ac.y + 128.0f * (ac.s / 1.3f)) + jumpH(ac);
            bubble(ac.x, top, ac.bub, clamp01(ac.bubT * 3.0f));
        }
    }
    castle_fx::drawParticles();

    // buttons
    float ba = a * clamp01((g_enter - 1.5f) / 0.8f);
    if (ba > 0.02f)
    {
        float mx = mouseX(), my = mouseY();
        drawButton(BX1, BY1, BX2, BY2, "CHEER!", inRect(mx, my, BX1, BY1, BX2, BY2), Col(0.80f, 0.30f, 0.38f, ba), ba);
        drawButton(CX1, CY1, CX2, CY2, "CLOSE THE BOOK", inRect(mx, my, CX1, CY1, CX2, CY2), Col(0.45f, 0.17f, 0.15f, ba), ba);
        text(720, 42, "Space = cheer", GLUT_BITMAP_HELVETICA_12, Col(0.30f, 0.18f, 0.10f, ba * 0.9f));
    }
}

bool overButton(float x, float y) { return inRect(x, y, BX1, BY1, BX2, BY2) || inRect(x, y, CX1, CY1, CX2, CY2); }

static int actorAt(float x, float y)
{
    for (int i = 0; i < W_COUNT; i++)
    {
        const Actor& a = g_a[i];
        float h = (i == W_DRAGON ? 90.0f : 110.0f * (a.s / 1.3f)), w = i == W_DRAGON ? 120.0f : 42.0f;
        float cy = i == W_DRAGON ? a.y + 40 : a.y + h / 2;
        if (std::fabs(x - a.x) < w && std::fabs(y - cy) < h / 2 + 10) return i;
    }
    return -1;
}

int click(float x, float y, float pageAlpha)
{
    if (pageAlpha < 0.6f) return CK_CONSUMED;
    if (inRect(x, y, CX1, CY1, CX2, CY2)) return CK_CLOSE;
    if (inRect(x, y, BX1, BY1, BX2, BY2)) { cheerAll(); return CK_CONSUMED; }
    if (std::hypot(x - STX, y - STY) < 30)
    {
        g_starTalk = 3.5f; castle_fx::sparkleBurst(STX, STY, 16, true); audio::play(audio::SFX_SPARKLE);
        say(W_TOCK, "I think I've seen it before...", 3.5f); jump(W_TOCK, 0.6f);
        return CK_CONSUMED;
    }
    int i = actorAt(x, y);
    if (i >= 0)
    {
        jump(i, 0.9f); g_a[i].wave = 2.0f; sayNext(i);
        castle_fx::sparkleBurst(g_a[i].x, g_a[i].y + 70, 14, true);
        castle_fx::confetti(g_a[i].x, g_a[i].y + 120, 18);
        audio::play(i == W_DRAGON ? audio::SFX_FLAP : audio::SFX_YIP);
        if (i == W_DRAGON) { g_dsp = 2.0f; castle_fx::swirl(g_a[i].x, g_a[i].y + 40, 20, true); }
        if (++g_clicks % 6 == 0) cheerAll();                         // a reward for playing with everybody
        return CK_CONSUMED;
    }
    castle_fx::sparkleBurst(x, y, 6, true);
    return CK_CONSUMED;
}

const char* hover(float x, float y, float pageAlpha)
{
    if (pageAlpha < 0.6f) return 0;
    if (overButton(x, y)) return "";
    if (std::hypot(x - STX, y - STY) < 30) return "A tiny glowing star";
    int i = actorAt(x, y);
    return i >= 0 ? NAMES[i] : 0;
}
}
