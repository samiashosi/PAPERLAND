#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <string>

#include "chapters/chapter3/castle_interactions.h"
#include "chapters/chapter3/castle_characters.h"
#include "chapters/chapter3/castle_layout.h"
#include "chapters/chapter3/castle_objects.h"
#include "chapters/chapter3/castle_state.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle;

namespace castle_ui
{
struct Toast { std::string text; float t, dur; bool on; };
static Toast g_toast = { "", 0, 0, false };
static float g_backHover = 0.0f;
static int   g_cursor = -1;
static const float BX1 = 40, BY1 = 28, BX2 = 228, BY2 = 76;      // same spot as Chapters 1 and 2

void init() { g_toast.on = false; g_backHover = 0.0f; resetCursor(); }
void resetCursor() { g_cursor = -1; glutSetCursor(GLUT_CURSOR_LEFT_ARROW); }
void setHover(bool c)
{
    int want = c ? 1 : 0;
    if (want == g_cursor) return;
    g_cursor = want;
    glutSetCursor(c ? GLUT_CURSOR_INFO : GLUT_CURSOR_LEFT_ARROW);
}
void toast(const std::string& text, float seconds) { g_toast.text = text; g_toast.t = 0; g_toast.dur = seconds; g_toast.on = true; }
void update(float dt) { if (g_toast.on) { g_toast.t += dt; if (g_toast.t >= g_toast.dur) g_toast.on = false; } }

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
    glLineWidth(1.0f);
    textCentered(134, 47, "BACK TO BOOK", GLUT_BITMAP_HELVETICA_18, Col(1.0f, 0.88f + 0.12f * g_backHover, 0.65f + 0.2f * g_backHover));
    glPopMatrix();
}

static void smallPanel(float x1, float y1, float x2, float y2)
{
    paperShadow(3, -3, 0.25f);
    panel(x1, y1, x2, y2, Col(0.99f, 0.91f, 0.72f, 0.95f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
}

void drawHUD(const char* label, const char* hint, bool paused)
{
    if (hint && hint[0])
    {
        float pulse = 0.5f + 0.5f * std::sin(now() * 3.0f);
        float w = (float)textWidth(hint, GLUT_BITMAP_HELVETICA_18) * 0.5f + 22;
        smallPanel(500 - w, 552, 500 + w, 582);
        textCentered(500, 560, hint, GLUT_BITMAP_HELVETICA_18, Col(0.42f + 0.1f * pulse, 0.23f, 0.12f));
    }
    if (label && label[0])
    {
        float w = (float)textWidth(label, GLUT_BITMAP_HELVETICA_12) + 16;
        float tx = std::min(mouseX() + 14, 930 - w), ty = std::min(mouseY() + 12, 540.0f);
        smallPanel(tx, ty, tx + w, ty + 22);
        text(tx + 8, ty + 7, label, GLUT_BITMAP_HELVETICA_12, Col(0.45f, 0.27f, 0.14f));
    }
    if (g_toast.on)
    {
        float a = clamp01(std::min(g_toast.t / 0.3f, (g_toast.dur - g_toast.t) / 0.4f));
        float w = 40.0f + (float)textWidth(g_toast.text, GLUT_BITMAP_HELVETICA_18) * 0.5f;
        float y = 510.0f + (1 - a) * 14.0f;
        paperShadow(3, -3, 0.25f * a);
        panel(500 - w, y - 8, 500 + w, y + 24, Col(1.0f, 0.95f, 0.78f, 0.97f * a), Col(0.78f, 0.55f, 0.20f, a));
        noShadow();
        textCentered(500, y + 3, g_toast.text, GLUT_BITMAP_HELVETICA_18, Col(0.42f, 0.23f, 0.12f, a));
    }
    if (paused)
    {
        overlay(Col(0.1f, 0.08f, 0.05f, 0.35f));
        textCentered(500, 330, "PAUSED", GLUT_BITMAP_TIMES_ROMAN_24, Col(1.0f, 0.95f, 0.8f));
        textCentered(500, 300, "Press P to continue", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.95f, 0.8f));
    }
}

bool hintButtonHit(float x, float y) { return inRect(x, y, 62, 604, 156, 640); }

void drawHintButton(bool glowing)
{
    bool hv = hintButtonHit(mouseX(), mouseY());
    float pulse = 0.5f + 0.5f * std::sin(now() * 4.0f);
    if (glowing) glow(109, 622, 70, Col(1.0f, 0.88f, 0.4f, 0.25f * pulse));
    paperShadow(3, -3, 0.3f);
    rect(62, 604, 156, 640, shade(Col(0.35f, 0.20f, 0.45f), hv ? 1.3f : 1.0f));
    noShadow();
    textCentered(109, 616, "? HINT", GLUT_BITMAP_HELVETICA_18, Col(1.0f, 0.92f, 0.7f));
}

void slotPos(int i, float& x, float& y) { x = 836.0f + i * 46.0f; y = 622.0f; }

void drawFragmentCounter(const bool got[3], float flash)
{
    paperShadow(3, -3, 0.25f);
    panel(790, 604, 940, 642, Col(0.99f, 0.91f, 0.72f, 0.95f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
    for (int i = 0; i < 3; i++)
    {
        float x, y; slotPos(i, x, y);
        if (got[i]) castle_obj::drawFragment(x, y, 0.75f + 0.12f * flash, 0.0f, 0.6f + 0.4f * flash);
        else { circle(x, y, 13, Col(0.75f, 0.62f, 0.45f, 0.5f)); textCentered(x, y - 6, "?", GLUT_BITMAP_HELVETICA_18, Col(0.5f, 0.36f, 0.22f, 0.8f)); }
    }
    text(800, 631, "Story Fragments", GLUT_BITMAP_HELVETICA_10, Col(0.45f, 0.27f, 0.14f));
}

void drawRoomTitle(const char* title)
{
    if (!title || !title[0]) return;
    float w = (float)textWidth(title, GLUT_BITMAP_HELVETICA_18) + 36;
    smallPanel(500 - w / 2, 606, 500 + w / 2, 638);
    textCentered(500, 616, title, GLUT_BITMAP_HELVETICA_18, Col(0.42f, 0.23f, 0.12f));
}

void drawEnding(float fade, float card)
{
    if (fade > 0.001f) overlay(Col(1.0f, 0.97f, 0.88f, clamp01(fade)));
    if (card > 0.001f)
    {
        float a = clamp01(card);
        float y = 340 + (1 - smooth(a)) * -20.0f;
        glow(500, y + 10, 280, Col(1.0f, 0.85f, 0.45f, 0.35f * a));
        textCentered(500, y + 20, "PAPERLAND - The End... or is it?", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.40f, 0.22f, 0.12f, a));
        star(500 - 230, y + 26, 9, 4, 5, now() * 40, Col(0.95f, 0.72f, 0.25f, a));
        star(500 + 230, y + 26, 9, 4, 5, -now() * 40, Col(0.95f, 0.72f, 0.25f, a));
        line(340, y, 660, y, 2, Col(0.78f, 0.55f, 0.20f, a));
    }
}
}
