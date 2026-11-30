#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>
#include <string>

#include "chapters/chapter2/village_story.h"
#include "chapters/chapter2/village_characters.h"
#include "shared/audio.h"
#include "shared/paper.h"

using namespace pl;
using namespace village_chara;

namespace village_story
{
struct Line { int who; const char* text; };

// Approved wording from the Chapter 2 design document - do not edit without approval.
static const Line S1[] = {
    { C_FLICK, "Pip, look! This village seems strangely quiet." },
    { C_PIP,   "Even the birds have stopped flying. Something is definitely wrong!" },
    { C_TOCK,  "Please help us! Our magical clock has stopped working!" } };
static const Line S2[] = {
    { C_FLICK, "What happened to the clock?" },
    { C_TOCK,  "Three magical gears disappeared last night." },
    { C_PIP,   "Then we need to find them!" },
    { C_OWL,   "Be careful, young explorers. Each gear is protected by an ancient puzzle." } };
static const Line S3[] = {
    { C_TOCK,  "You found the Golden Gear! The windmill can finally work again!" },
    { C_PIP,   "Two more gears to go!" },
    { C_FLICK, "Let's keep exploring!" } };
static const Line S4a[] = {
    { C_OWL,   "The three gears are finally together. Now place them in their correct positions." } };
static const Line S4b[] = {
    { C_PIP,   "I think we did it!" },
    { C_FLICK, "Look! The clock is moving again!" },
    { C_TOCK,  "You saved our village!" } };

static const Line* g_lines = 0;
static int   g_n = 0, g_i = 0, g_scene = 0, g_finished = 0;
static bool  g_on = false;
static float g_t = 0.0f;          // time on the current line
static float g_slide = 0.0f;      // panel slide 0..1
static bool  g_closing = false;

static const float PX1 = 240, PX2 = 840, PY1 = 14, PY2 = 98;
static const float NX1 = 742, NX2 = 832, NY1 = 22, NY2 = 52;

static const char* sceneName(int s) { (void)s; return ""; }

void init() { g_on = false; g_finished = 0; g_slide = 0; g_closing = false; g_scene = 0; setSpeaker(-1); }

static void beginLine()
{
    g_t = 0.0f;
    const Line& l = g_lines[g_i];
    setSpeaker(l.who);
    if (l.who <= C_OWL) setMood(l.who, M_WAVE, 0.01f);   // reset any old mood; talking is driven by the speaker
    audio::play(audio::SFX_STORY);
}

void start(int scene)
{
    switch (scene)
    {
    case S_ARRIVAL:      g_lines = S1;  g_n = 3; break;
    case S_CLOCK_INTRO:  g_lines = S2;  g_n = 4; break;
    case S_GOLD_FOUND:   g_lines = S3;  g_n = 3; break;
    case S_REPAIR_BEGIN: g_lines = S4a; g_n = 1; break;
    case S_REPAIR_END:   g_lines = S4b; g_n = 3; break;
    default: return;
    }
    (void)sceneName;
    g_scene = scene; g_i = 0; g_on = true; g_closing = false;
    beginLine();
}

void restartScene() { if (g_scene) start(g_scene); }
bool active() { return g_on || g_closing; }
int  currentScene() { return g_scene; }
int  takeFinished() { int f = g_finished; g_finished = 0; return f; }

static int charsShown() { return (int)(g_t * 38.0f); }

void update(float dt)
{
    if (g_on) g_t += dt;
    float target = g_on ? 1.0f : 0.0f;
    g_slide += (target - g_slide) * clamp01(dt * 9.0f);
    if (g_closing && g_slide < 0.02f) { g_closing = false; g_slide = 0; }
}

void advance()
{
    if (!g_on) return;
    int len = (int)std::strlen(g_lines[g_i].text);
    if (charsShown() < len) { g_t = len / 38.0f + 0.01f; return; }    // finish typing first
    audio::play(audio::SFX_NEXT);
    if (g_i + 1 < g_n) { g_i++; beginLine(); return; }
    g_on = false; g_closing = true;
    setSpeaker(-1);
    g_finished = g_scene;
}

bool click(float x, float y)
{
    if (!g_on) return false;
    if (inRect(x, y, NX1, NY1, NX2, NY2) || inRect(x, y, PX1, PY1, PX2, PY2)) advance();
    return true;                                  // dialogue blocks the world behind it
}

void draw()
{
    if (g_slide < 0.02f) return;
    int idx = g_on ? g_i : g_n - 1;
    const Line& l = g_lines[idx];
    float off = (1.0f - smooth(g_slide)) * -120.0f;
    glPushMatrix();
    glTranslatef(0, off, 0);
    paperShadow(4, -4, 0.3f);
    panel(PX1, PY1, PX2, PY2, Col(0.99f, 0.92f, 0.74f, 0.97f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
    // portrait on a paper disc
    circle(PX1 + 48, 56, 36, Col(0.86f, 0.70f, 0.45f));
    circle(PX1 + 48, 56, 33, Col(1.0f, 0.96f, 0.84f));
    drawPortrait(l.who, PX1 + 48, 56, 30);
    // name tag
    text(PX1 + 96, 80, name(l.who), GLUT_BITMAP_HELVETICA_18, Col(0.62f, 0.30f, 0.14f));
    // typewriter text
    std::string full = l.text;
    int shown = g_on ? std::min((int)full.size(), charsShown()) : (int)full.size();
    std::vector<std::string> rows = wrapText(full, GLUT_BITMAP_HELVETICA_18, 395);
    int left = shown;
    for (size_t r = 0; r < rows.size() && r < 3; r++)
    {
        int n = std::min(left, (int)rows[r].size());
        if (n > 0) text(PX1 + 96, 56 - (float)r * 20.0f, rows[r].substr(0, n), GLUT_BITMAP_HELVETICA_18, Col(0.30f, 0.18f, 0.10f));
        left -= (int)rows[r].size() + 1;     // wrapText drops the space at the break
    }
    // Next button
    if (g_on)
    {
        bool hover = inRect(mouseX(), mouseY(), NX1, NY1, NX2, NY2);
        float pulse = 0.5f + 0.5f * std::sin(now() * 5.0f);
        bool done = shown >= (int)full.size();
        rect(NX1, NY1, NX2, NY2, shade(Col(0.45f, 0.17f, 0.15f), hover ? 1.3f : 1.0f + (done ? 0.12f * pulse : 0.0f)));
        textCentered((NX1 + NX2) / 2, NY1 + 9, idx + 1 < g_n ? "NEXT >" : "OK >", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.68f));
        text(PX2 - 100, PY2 - 14, "Space = next", GLUT_BITMAP_HELVETICA_12, Col(0.55f, 0.40f, 0.26f, 0.8f));
    }
    glPopMatrix();
}
}
