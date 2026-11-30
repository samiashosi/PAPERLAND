#include <GL/freeglut.h>
#include <cmath>
#include <string>

#include "chapters/chapter2/village_interactions.h"
#include "chapters/chapter2/village_objects.h"
#include "chapters/chapter2/village_state.h"
#include "shared/audio.h"
#include "shared/paper.h"

using namespace pl;
using namespace village;

namespace village_ui
{
struct Toast { std::string title, body; float t, dur; bool on; };
static Toast g_toast = { "", "", 0, 0, false };
static float g_pulse[3] = { 0, 0, 0 };
static float g_backHover = 0.0f;
static int   g_cursor = -1;

struct Fly { bool on; int type; float x0, y0, t; };
static Fly g_fly = { false, 0, 0, 0, 0 };

static float g_turn = -1.0f;           // 0..1 while turning, <0 idle
static bool  g_turnMid = false, g_turnMidFired = false;
static const float TURN_TIME = 1.1f;

static const float BX1 = 40, BY1 = 28, BX2 = 228, BY2 = 76;      // same spot as Chapter 1
static const float CR_X = 770.0f, CR_Y = 622.0f;                 // gear counter

static void iconPos(int i, float& x, float& y) { x = CR_X + 26 + i * 36.0f; y = CR_Y; }

void init()
{
    g_toast.on = false; g_fly.on = false; g_backHover = 0.0f; g_turn = -1.0f; g_turnMid = false;
    for (int i = 0; i < 3; i++) g_pulse[i] = 0;
    resetCursor();
}

void resetCursor() { g_cursor = -1; glutSetCursor(GLUT_CURSOR_LEFT_ARROW); }

void setHover(bool c)
{
    int want = c ? 1 : 0;
    if (want == g_cursor) return;
    g_cursor = want;
    glutSetCursor(c ? GLUT_CURSOR_INFO : GLUT_CURSOR_LEFT_ARROW);
}

void toast(const std::string& title, const std::string& body, float seconds)
{
    g_toast.title = title; g_toast.body = body; g_toast.t = 0; g_toast.dur = seconds; g_toast.on = true;
}

void flyGear(int type, float x0, float y0)
{
    g_fly.on = true; g_fly.type = type; g_fly.x0 = x0; g_fly.y0 = y0; g_fly.t = 0;
}
bool gearFlying() { return g_fly.on; }

void update(float dt)
{
    if (g_turn >= 0)
    {
        g_turn += dt / TURN_TIME;
        if (g_turn >= 0.5f && !g_turnMidFired) { g_turnMidFired = true; g_turnMid = true; }
        if (g_turn >= 1.0f) g_turn = -1.0f;
    }
    if (g_toast.on) { g_toast.t += dt; if (g_toast.t >= g_toast.dur) g_toast.on = false; }
    for (int i = 0; i < 3; i++) g_pulse[i] = g_pulse[i] > 0 ? g_pulse[i] - dt : 0;
    if (g_fly.on)
    {
        g_fly.t += dt;
        if (g_fly.t >= 1.3f) { g_fly.on = false; g_pulse[g_fly.type] = 0.8f; }
    }
}

bool backButtonHit(float x, float y) { return inRect(x, y, BX1, BY1, BX2, BY2); }

void drawBackButton()
{
    bool hover = backButtonHit(mouseX(), mouseY());
    g_backHover += ((hover ? 1.0f : 0.0f) - g_backHover) * clamp01(dt() * 12.0f);
    paperShadow(4, -4, 0.3f);
    Col fill = shade(Col(0.35f, 0.12f, 0.12f), 1.0f + 0.25f * g_backHover);
    glPushMatrix();
    glTranslatef(0, 2.0f * g_backHover, 0);
    rect(BX1, BY1, BX2, BY2, fill);
    noShadow();
    glColor4f(0.86f, 0.69f, 0.38f, 1.0f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(BX1, BY1); glVertex2f(BX2, BY1); glVertex2f(BX2, BY2); glVertex2f(BX1, BY2);
    glEnd();
    textCentered(134, 47, "BACK TO BOOK", GLUT_BITMAP_HELVETICA_18,
                 Col(1.0f, 0.88f + 0.12f * g_backHover, 0.65f + 0.2f * g_backHover));
    glPopMatrix();
}

static void smallPanel(float x1, float y1, float x2, float y2)
{
    paperShadow(3, -3, 0.25f);
    panel(x1, y1, x2, y2, Col(0.99f, 0.91f, 0.72f, 0.95f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
}

void startPageTurn() { if (g_turn >= 0) return; g_turn = 0; g_turnMid = false; g_turnMidFired = false; audio::play(audio::SFX_PAGE); }
bool pageTurning() { return g_turn >= 0; }
bool takePageTurnMid() { bool m = g_turnMid; g_turnMid = false; return m; }

void drawHUD(const char* location, bool paused)
{
    const State& s = st();

    // tiny hover tag next to the cursor (no fixed title or location panels: the village is the star)
    if (location && location[0])
    {
        float w = (float)textWidth(location, GLUT_BITMAP_HELVETICA_12) + 16;
        float tx = std::min(mouseX() + 14, 930 - w), ty = std::min(mouseY() + 12, 570.0f);
        smallPanel(tx, ty, tx + w, ty + 22);
        text(tx + 8, ty + 7, location, GLUT_BITMAP_HELVETICA_12, Col(0.45f, 0.27f, 0.14f));
    }

    // gear counter with three icons
    smallPanel(CR_X, 604, 938, 640);
    for (int i = 0; i < 3; i++)
    {
        float x, y; iconPos(i, x, y);
        float pu = g_pulse[i] > 0 ? 1.0f + 0.4f * std::sin(g_pulse[i] / 0.8f * PI) : 1.0f;
        bool flying = g_fly.on && g_fly.type == i;
        if (s.gear[i] && !flying) village_obj::drawGear(x, y, 12.0f * pu, i, now() * 20.0f, 1.0f, g_pulse[i] > 0);
        else village_obj::drawGear(x, y, 12.0f, i, 0, 0.22f, false);
    }
    char buf[16]; snprintf(buf, sizeof buf, "%d / 3", gearCount());
    text(CR_X + 126, 616, buf, GLUT_BITMAP_HELVETICA_18, Col(0.42f, 0.23f, 0.12f));

    // toast under the title
    if (g_toast.on)
    {
        float a = std::min(1.0f, std::min(g_toast.t / 0.3f, (g_toast.dur - g_toast.t) / 0.4f));
        a = clamp01(a);
        float w = 170.0f + std::max(textWidth(g_toast.title, GLUT_BITMAP_HELVETICA_18), textWidth(g_toast.body, GLUT_BITMAP_HELVETICA_12)) * 0.5f;
        float y = 560.0f + (1 - a) * 14.0f;
        glPushMatrix();
        paperShadow(3, -3, 0.25f * a);
        panel(500 - w, y - 8, 500 + w, y + 32, Col(1.0f, 0.95f, 0.78f, 0.97f * a), Col(0.78f, 0.55f, 0.20f, a));
        noShadow();
        textCentered(500, y + 15, g_toast.title, GLUT_BITMAP_HELVETICA_18, Col(0.42f, 0.23f, 0.12f, a));
        textCentered(500, y - 3, g_toast.body, GLUT_BITMAP_HELVETICA_12, Col(0.50f, 0.34f, 0.20f, a));
        glPopMatrix();
    }

    if (paused)
    {
        overlay(Col(0.1f, 0.08f, 0.05f, 0.35f));
        textCentered(500, 330, "PAUSED", GLUT_BITMAP_TIMES_ROMAN_24, Col(1.0f, 0.95f, 0.8f));
        textCentered(500, 300, "Press P to continue", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.95f, 0.8f));
    }

    // flying reward gear
    if (g_fly.on)
    {
        float p = clamp01(g_fly.t / 1.3f);
        float tx, ty; iconPos(g_fly.type, tx, ty);
        float rise = stage(p, 0.0f, 0.35f), fly = stage(p, 0.35f, 1.0f);
        float x = lerp(g_fly.x0, 500.0f, rise), y = lerp(g_fly.y0, g_fly.y0 + 90.0f, rise);
        x = lerp(x, tx, fly); y = lerp(y, ty, fly);
        float r = lerp(lerp(8.0f, 34.0f, rise), 12.0f, fly);
        village_obj::drawGear(x, y, r, g_fly.type, p * 540.0f, 1.0f, true);
    }
}

void drawPageTurn()
{
    if (g_turn < 0) return;
    float p = g_turn;
    float x0, x1;                                  // covered span of the page
    if (p < 0.5f) { x0 = 1000.0f * (1.0f - smooth(p * 2.0f)); x1 = 1000.0f; }
    else          { x0 = 0.0f; x1 = 1000.0f * (1.0f - smooth(p * 2.0f - 1.0f)); }
    if (x1 - x0 < 2.0f) return;
    float edge = (p < 0.5f) ? x0 : x1;             // moving fold line
    rect(x0, 0, x1, 650, Col(0.98f, 0.93f, 0.78f));
    // paper grain and the lifted-edge shading
    for (int i = 0; i < 12; i++) line(x0, 40.0f + i * 52.0f, x1, 40.0f + i * 52.0f, 1.0f, Col(0.85f, 0.78f, 0.60f, 0.25f));
    float sw = 70.0f;
    if (p < 0.5f) { rectGradH(edge, 0, edge + sw, 650, Col(0.45f, 0.32f, 0.18f, 0.45f), Col(0.45f, 0.32f, 0.18f, 0.0f)); rectGradH(edge - 28, 0, edge, 650, Col(0.2f, 0.12f, 0.05f, 0.0f), Col(0.2f, 0.12f, 0.05f, 0.35f)); }
    else          { rectGradH(edge - sw, 0, edge, 650, Col(0.45f, 0.32f, 0.18f, 0.0f), Col(0.45f, 0.32f, 0.18f, 0.45f)); rectGradH(edge, 0, edge + 28, 650, Col(0.2f, 0.12f, 0.05f, 0.35f), Col(0.2f, 0.12f, 0.05f, 0.0f)); }
    // the middle of the turn: a title card on the blank page
    float mid = 1.0f - std::fabs(p - 0.5f) * 4.0f;
    if (mid > 0) textCentered(500, 325, "~ turning the page ~", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.55f, 0.38f, 0.20f, clamp01(mid)));
}

// ------------------------------------------------------------
// completion panel
// ------------------------------------------------------------
static const float RB_X1 = 285, RB_X2 = 485, RP_X1 = 515, RP_X2 = 715, BTN_Y1 = 200, BTN_Y2 = 248;

static void button(float x1, float x2, const char* label, bool primary)
{
    bool hover = inRect(mouseX(), mouseY(), x1, BTN_Y1, x2, BTN_Y2);
    paperShadow(3, -3, 0.28f);
    Col fill = primary ? Col(0.50f, 0.20f, 0.17f) : Col(0.35f, 0.12f, 0.12f);
    rect(x1, BTN_Y1 + (hover ? 2 : 0), x2, BTN_Y2 + (hover ? 2 : 0), shade(fill, hover ? 1.25f : 1.0f));
    noShadow();
    textCentered((x1 + x2) / 2, BTN_Y1 + 18 + (hover ? 2 : 0), label, GLUT_BITMAP_HELVETICA_18, Col(1.0f, 0.9f, 0.68f));
}

void drawComplete(float t)
{
    overlay(Col(0.12f, 0.09f, 0.05f, 0.45f * smooth(clamp01(t / 0.6f))));
    float a = easeOutBack(clamp01(t / 0.7f));
    glPushMatrix();
    glTranslatef(500, 335, 0); glScalef(a, a, 1); glTranslatef(-500, -335, 0);
    paperShadow(6, -6, 0.3f);
    panel(235, 170, 765, 505, Col(0.99f, 0.93f, 0.76f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
    glow(500, 470, 150, Col(1.0f, 0.88f, 0.45f, 0.35f));
    textCentered(500, 462, "CHAPTER 2 COMPLETE", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.42f, 0.18f, 0.12f));
    textCentered(500, 436, "The Mystery of the Missing Clock", GLUT_BITMAP_HELVETICA_18, Col(0.52f, 0.32f, 0.18f));

    // three gears
    for (int i = 0; i < 3; i++)
    {
        float k = easeOutBack(clamp01((t - 0.4f - i * 0.25f) / 0.5f));
        village_obj::drawGear(400 + i * 100, 385, 30.0f * k, i, now() * (14.0f + i * 5.0f) * (i == 1 ? -1 : 1), 1.0f, true);
    }
    const char* lines[3] = { "Three gears recovered", "Clock mechanism restored", "Paper Village saved" };
    for (int i = 0; i < 3; i++)
    {
        float k = clamp01((t - 1.0f - i * 0.35f) / 0.4f);
        textCentered(500, 336 - i * 24.0f, lines[i], GLUT_BITMAP_HELVETICA_18, Col(0.40f, 0.26f, 0.14f, k));
        star(500 - textWidth(lines[i], GLUT_BITMAP_HELVETICA_18) / 2 - 16, 336 - i * 24.0f + 5, 7, 3, 5, 0, Col(0.95f, 0.72f, 0.20f, k));
    }
    textCentered(500, 260, "Chapter 3 is now unlocked in the chapter menu.", GLUT_BITMAP_HELVETICA_12, Col(0.50f, 0.34f, 0.20f, clamp01(t - 2.0f)));
    button(RB_X1, RB_X2, "Return to Book", true);
    button(RP_X1, RP_X2, "Replay Chapter 2", false);
    glPopMatrix();
}

int completeClick(float x, float y)
{
    if (inRect(x, y, RB_X1, BTN_Y1, RB_X2, BTN_Y2)) return 1;
    if (inRect(x, y, RP_X1, BTN_Y1, RP_X2, BTN_Y2)) return 2;
    return 0;
}
}
