// ============================================================
// game.cpp - chapter registry and routing
// ============================================================
#include <GL/freeglut.h>
#include <cstdio>
#include <string>
#include "core/game.h"
#include "shared/paper.h"
#include "core/chapter.h"
#include "shared/book_animation.h"
#include "chapters/chapter1/chapter1.h"
#include "chapters/chapter2/chapter2.h"
#include "chapters/chapter3/chapter3.h"

namespace game
{
static const Chapter* g_chapters[MAX_CHAPTERS] = { 0, 0, 0, 0 };
static int g_active = 1;
static bool g_done[MAX_CHAPTERS] = { false, false, false, false };
static bool g_started1 = false;

// "continue to the next chapter?" prompt after Chapter 1 and Chapter 2 when the player used START
static bool  g_seq = false, g_prompt = false, g_promptShown = false;
static float g_promptWait = 0.0f, g_promptT = 0.0f;
static const float PR_X1 = 300, PR_X2 = 700, PR_Y1 = 210, PR_Y2 = 440;
static const float YES_X1 = 322, YES_X2 = 490, NO_X1 = 510, NO_X2 = 678, BT_Y1 = 232, BT_Y2 = 286;

static const Chapter* current() { return g_chapters[g_active - 1]; }

void init()
{
    g_chapters[0] = &chapter1();         // Chapter 1: The Enchanted Forest
    g_chapters[1] = &chapter2();      // Chapter 2: The Paper Village
    g_chapters[2] = &chapter3();      // Chapter 3: The Magical Castle
    // g_chapters[3] = &chapter4();

    // the book shows whichever chapter is active
    setBookContent(start, update, draw);
}

bool selectChapter(int number)
{
    if (number < 1 || number > MAX_CHAPTERS || !g_chapters[number - 1]) return false;
    g_active = number;
    if (number == 1) g_started1 = true;
    return true;
}

bool chapterUnlocked(int number)
{
    if (number == 1) return g_started1 || g_done[0];
    if (number < 1 || number > MAX_CHAPTERS) return false;
    return g_done[number - 2];
}

int activeChapter() { return g_active; }

void beginSequence(bool on) { g_seq = on; g_prompt = false; g_promptShown = false; g_promptWait = 0; }
bool promptActive() { return g_prompt; }

static bool nextBuilt() { return g_active < MAX_CHAPTERS && g_chapters[g_active] != 0; }
bool promptPending() { return g_prompt || (g_seq && !g_promptShown && nextBuilt()); }

static void continueToNext()
{
    g_prompt = false; g_promptShown = false; g_promptWait = 0;
    int next = g_active + 1;
    g_seq = (next < MAX_CHAPTERS && g_chapters[next] != 0);        // keep offering until the last built chapter
    if (selectChapter(next)) startBookAnimation();                 // the book re-opens on the next chapter
}

void start()
{
    g_prompt = false; g_promptShown = false; g_promptWait = 0;
    if (current() && current()->start) current()->start();
}
void update()
{
    if (current() && current()->update) current()->update();
    if (current() && current()->isComplete && current()->isComplete()) g_done[g_active - 1] = true;

    if (g_seq && nextBuilt() && !g_promptShown && current() && current()->isComplete && current()->isComplete())
    {
        g_promptWait += pl::dt();
        if (g_promptWait > 4.0f) { g_prompt = true; g_promptShown = true; g_promptT = 0; }   // after the "light has returned" message
    }
    if (g_prompt) g_promptT += pl::dt();
}

void drawPrompt()
{
    if (!g_prompt) return;
    using namespace pl;
    float a = easeOutBack(clamp01(g_promptT / 0.5f));
    overlay(Col(0.12f, 0.09f, 0.05f, 0.45f * smooth(clamp01(g_promptT / 0.4f))));
    glPushMatrix();
    glTranslatef(500, 325, 0); glScalef(a, a, 1); glTranslatef(-500, -325, 0);
    paperShadow(6, -6, 0.3f);
    panel(PR_X1, PR_Y1, PR_X2, PR_Y2, Col(0.99f, 0.93f, 0.76f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
    glow(500, 410, 120, Col(1.0f, 0.88f, 0.45f, 0.3f));
    char head[48];
    snprintf(head, sizeof head, "CHAPTER %d COMPLETE", g_active);
    std::string next = std::string("Continue to ") + (nextBuilt() ? g_chapters[g_active]->title : "the next chapter") + "?";
    textCentered(500, 400, head, GLUT_BITMAP_TIMES_ROMAN_24, Col(0.42f, 0.18f, 0.12f));
    textCentered(500, 366, g_active == 1 ? "The forest is bright again." : "The village is alive again.", GLUT_BITMAP_HELVETICA_18, Col(0.50f, 0.32f, 0.18f));
    textCentered(500, 336, next, GLUT_BITMAP_HELVETICA_18, Col(0.40f, 0.26f, 0.14f));
    textCentered(500, 306, "(Y / Enter = yes,  N / Esc = stay here)", GLUT_BITMAP_HELVETICA_12, Col(0.55f, 0.40f, 0.26f));
    for (int i = 0; i < 2; i++)
    {
        float x1 = i == 0 ? YES_X1 : NO_X1, x2 = i == 0 ? YES_X2 : NO_X2;
        bool hv = inRect(mouseX(), mouseY(), x1, BT_Y1, x2, BT_Y2);
        paperShadow(3, -3, 0.28f);
        rect(x1, BT_Y1 + (hv ? 2 : 0), x2, BT_Y2 + (hv ? 2 : 0), shade(i == 0 ? Col(0.50f, 0.20f, 0.17f) : Col(0.35f, 0.12f, 0.12f), hv ? 1.25f : 1.0f));
        noShadow();
        textCentered((x1 + x2) / 2, BT_Y1 + 20 + (hv ? 2 : 0), i == 0 ? "Continue" : "Not now", GLUT_BITMAP_HELVETICA_18, Col(1.0f, 0.9f, 0.68f));
    }
    glPopMatrix();
}

bool promptClick(float x, float y)
{
    if (!g_prompt || g_promptT < 0.4f) return true;
    if (pl::inRect(x, y, YES_X1, BT_Y1, YES_X2, BT_Y2)) continueToNext();
    else if (pl::inRect(x, y, NO_X1, BT_Y1, NO_X2, BT_Y2)) g_prompt = false;
    return true;
}
bool chapterCompleted(int number)
{
    return number >= 1 && number <= MAX_CHAPTERS && g_done[number - 1];
}
void draw()   { if (current() && current()->draw)   current()->draw(); }

bool mouseClick(float x, float y)
{
    return current() && current()->mouseClick && current()->mouseClick(x, y);
}
void mouseMove(float x, float y)
{
    if (current() && current()->mouseMove) current()->mouseMove(x, y);
}
void key(unsigned char k)
{
    if (g_prompt)
    {
        if (k == 13 || k == 'y' || k == 'Y') continueToNext();
        else if (k == 'n' || k == 'N') g_prompt = false;
        return;
    }
    if (current() && current()->key) current()->key(k);
}
void specialKey(int k)
{
    if (current() && current()->specialKey) current()->specialKey(k);
}
bool backButtonHit(float x, float y)
{
    return current() && current()->backButtonHit && current()->backButtonHit(x, y);
}
bool isComplete()
{
    return current() && current()->isComplete && current()->isComplete();
}
bool escape()
{
    if (g_prompt) { g_prompt = false; return true; }
    return current() && current()->escape && current()->escape();
}
} // namespace game
