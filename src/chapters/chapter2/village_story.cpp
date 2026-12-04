#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "chapters/chapter2/village_story.h"
#include "chapters/chapter2/village_characters.h"
#include "shared/audio.h"
#include "shared/paper.h"

using namespace pl;
using namespace village_chara;

namespace village_story
{
const int NARR = -1;                       // narrator (no portrait)
struct Line { int who; const char* text; };

// ---- Scene 1 ----
static const Line S1[] = {
    { NARR, "Beyond the winding paths of the Enchanted Forest, Flick and Pip discovered a village unlike any they had seen before." },
    { NARR, "Tiny paper houses stood beneath the golden morning sun. Colorful flowers decorated the gardens, and a magnificent clock tower rose above the rooftops." },
    { NARR, "A beautiful windmill stood nearby, while a fountain rested at the heart of the village. The marketplace was filled with little stalls, waiting for another busy day." },
    { NARR, "But something was terribly wrong. The village was silent." },
    { NARR, "The windmill stood still. The fountain had fallen quiet. Even the birds seemed to have disappeared from the sky." },
    { C_FLICK, "Pip, look! This village seems strangely quiet." },
    { C_PIP,   "Even the birds have stopped flying. Something is definitely wrong!" } };
// ---- Scene 2 ----
static const Line S2[] = {
    { NARR, "As the two friends walked closer to the village square, they noticed the enormous clock tower. Its hands had stopped moving." },
    { NARR, "The clock that once guided the village through every sunrise and sunset was now silent. Without its magic, the village had lost its rhythm." },
    { NARR, "Suddenly, someone hurried towards them. It was Tock, a young mouse inventor who knew the secrets of the village clock." },
    { C_TOCK,  "Please help us! Our magical clock has stopped working!" },
    { C_FLICK, "What happened to the clock?" },
    { C_TOCK,  "Three magical gears disappeared last night." },
    { C_PIP,   "Then we need to find them!" },
    { NARR, "Tock explained that the three missing gears were essential to the clock's magic. Without them, the village could not return to its usual lively state." },
    { NARR, "But finding them would not be easy. Each gear had been hidden behind an ancient puzzle." } };
// ---- Scene 3 ----
static const Line S3[] = {
    { NARR, "There was only one person who knew the ancient secrets of the magical clock: Professor Owl, the village's wise clockmaker." },
    { NARR, "Surrounded by old books, paper blueprints, and mysterious mechanical objects, Professor Owl welcomed the young explorers." },
    { NARR, "He knew that recovering the three gears would require patience, observation, and careful thinking." },
    { C_OWL,   "Be careful, young explorers. Each gear is protected by an ancient puzzle." },
    { NARR, "Flick and Pip looked at one another. Their journey had become more than an ordinary visit to a quiet village." },
    { NARR, "They had a mystery to solve, and the village was waiting for their help." },
    { NARR, "The search for the three magical gears began." } };
// ---- Scene 4: one illustrated page per gear ----
static const Line SA[] = {
    { NARR, "At the edge of the village stood the old windmill. Its great blades had stopped turning, and the machinery inside had fallen silent." },
    { NARR, "Somewhere within its mechanism was the Golden Gear." },
    { NARR, "But the windmill would only reveal it when its blades were arranged correctly." } };
static const Line SB[] = {
    { NARR, "Next, Flick and Pip reached the marketplace. The colorful stalls were still there, but the familiar bustle of village life had disappeared." },
    { NARR, "Fruits rested neatly on the stalls, waiting for the market to awaken." },
    { NARR, "Hidden among the marketplace's secrets was the Silver Gear. To discover it, the explorers needed to understand the correct order of the fruit sequence." } };
static const Line SC[] = {
    { NARR, "Finally, the friends arrived at the village fountain. Its water had stopped flowing, leaving the fountain quiet and still." },
    { NARR, "Beneath its decorative paper structure lay the secret of the Crystal Gear." },
    { NARR, "The water needed a clear path to flow again." } };
// ---- Scene 5 ----
static const Line S5[] = {
    { NARR, "With the Golden Gear, Silver Gear, and Crystal Gear finally recovered, Flick and Pip returned to the great clock tower." },
    { NARR, "The three gears were the missing pieces of the village's magical heart." },
    { NARR, "But one final task remained. The gears needed to be placed in their correct positions inside the ancient clock mechanism." } };
// ---- Scene 6 ----
static const Line S6[] = {
    { NARR, "A soft golden light spread through the clock tower. The gears began to turn. Slowly, the clock hands moved again." },
    { NARR, "And then, something wonderful happened. The windmill began spinning. Water danced through the fountain." },
    { NARR, "Birds returned to the sky, flowers swayed gently in the breeze, and the quiet village slowly came alive again." },
    { NARR, "The villagers gathered around the clock tower, filled with happiness and relief. The mystery of the missing clock had finally been solved." },
    { NARR, "\"The clock is moving again!\"" },
    { NARR, "\"You saved our village!\"" },
    { NARR, "The village was alive once more, and Flick and Pip had taken another step forward in their journey. The mystery of the Forgotten Star still awaited them beyond the village." } };

static const Line* g_lines = 0;
static int   g_n = 0, g_i = 0, g_scene = 0, g_finished = 0;
static bool  g_on = false, g_closing = false, g_skipIntro = false;
static float g_t = 0.0f, g_slide = 0.0f;

static const float PX1 = 240, PX2 = 940, PY1 = 14, PY2 = 98;
static const float NX1 = 846, NX2 = 932, NY1 = 20, NY2 = 48;
static const float SX1 = 790, SX2 = 936, SY1 = 102, SY2 = 126;      // SKIP STORY pill above the page

void init() { g_skipIntro = false; g_on = false; g_finished = 0; g_slide = 0; g_closing = false; g_scene = 0; setSpeaker(-1); }

static float cps() { return g_lines[g_i].who == NARR ? 62.0f : 40.0f; }

static void beginLine()
{
    g_t = 0.0f;
    const Line& l = g_lines[g_i];
    setSpeaker(l.who);
    if (l.who == NARR) audio::play(audio::SFX_PAGE); else audio::play(audio::SFX_STORY);
}

void start(int scene)
{
    switch (scene)
    {
    case S_ARRIVAL:      g_lines = S1; g_n = (int)(sizeof(S1) / sizeof(S1[0])); break;
    case S_CLOCK_INTRO:  g_lines = S2; g_n = (int)(sizeof(S2) / sizeof(S2[0])); break;
    case S_OWL:          g_lines = S3; g_n = (int)(sizeof(S3) / sizeof(S3[0])); break;
    case S_PAGE_A:       g_lines = SA; g_n = (int)(sizeof(SA) / sizeof(SA[0])); break;
    case S_PAGE_B:       g_lines = SB; g_n = (int)(sizeof(SB) / sizeof(SB[0])); break;
    case S_PAGE_C:       g_lines = SC; g_n = (int)(sizeof(SC) / sizeof(SC[0])); break;
    case S_REPAIR_BEGIN: g_lines = S5; g_n = (int)(sizeof(S5) / sizeof(S5[0])); break;
    case S_ENDING:       g_lines = S6; g_n = (int)(sizeof(S6) / sizeof(S6[0])); break;
    default: return;
    }
    if (g_skipIntro && scene <= S_OWL)             // the player chose to skip the story: no intro pages
    {
        g_scene = scene; g_on = false; g_closing = false; g_finished = scene;
        if (scene == S_OWL) g_skipIntro = false;
        return;
    }
    if (scene > S_OWL) g_skipIntro = false;
    g_scene = scene; g_i = 0; g_on = true; g_closing = false;
    beginLine();
}

void skipScene()
{
    if (!g_on) return;
    audio::play(audio::SFX_NEXT);
    if (g_scene < S_OWL) g_skipIntro = true;        // Scenes 1-2: skip the rest of the introduction too
    g_on = false; g_closing = true;
    setSpeaker(-1);
    g_finished = g_scene;
}

void restartScene() { if (g_scene && g_on) start(g_scene); }
bool active() { return g_on || g_closing; }
bool skippingIntro() { return g_skipIntro; }
int  currentScene() { return g_scene; }
int  takeFinished() { int f = g_finished; g_finished = 0; return f; }

static int charsShown() { return (int)(g_t * cps()); }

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
    if (charsShown() < len) { g_t = len / cps() + 0.01f; return; }    // finish typing first
    audio::play(audio::SFX_NEXT);
    if (g_i + 1 < g_n) { g_i++; beginLine(); return; }
    g_on = false; g_closing = true;
    setSpeaker(-1);
    g_finished = g_scene;
}

bool panelHit(float x, float y) { return g_on && (inRect(x, y, PX1, PY1, PX2, PY2) || inRect(x, y, SX1, SY1, SX2, SY2)); }

bool click(float x, float y)
{
    if (!panelHit(x, y)) return false;
    if (inRect(x, y, SX1, SY1, SX2, SY2)) { skipScene(); return true; }
    advance();
    return true;
}

void draw()
{
    if (g_slide < 0.02f) return;
    int idx = g_on ? g_i : g_n - 1;
    const Line& l = g_lines[idx];
    bool narr = l.who == NARR;
    float off = (1.0f - smooth(g_slide)) * -120.0f;
    glPushMatrix();
    glTranslatef(0, off, 0);
    paperShadow(4, -4, 0.3f);
    panel(PX1, PY1, PX2, PY2, narr ? Col(1.0f, 0.95f, 0.80f, 0.97f) : Col(0.99f, 0.92f, 0.74f, 0.97f), Col(0.66f, 0.43f, 0.22f));
    noShadow();

    float tx = PX1 + 28, tw = 570;
    if (!narr)
    {
        circle(PX1 + 48, 56, 36, Col(0.86f, 0.70f, 0.45f));
        circle(PX1 + 48, 56, 33, Col(1.0f, 0.96f, 0.84f));
        drawPortrait(l.who, PX1 + 48, 56, 30);
        text(PX1 + 96, 80, name(l.who), GLUT_BITMAP_HELVETICA_18, Col(0.62f, 0.30f, 0.14f));
        tx = PX1 + 96; tw = 500;
    }
    else
    {
        // little page-corner ornament instead of a portrait
        tri(PX1, PY1 + 22, PX1, PY1, PX1 + 22, PY1, Col(0.86f, 0.70f, 0.45f, 0.8f));
        star(PX1 + 12, PY2 - 12, 5, 2.2f, 5, 0, Col(0.90f, 0.70f, 0.25f, 0.8f));
    }

    std::string full = l.text;
    int shown = g_on ? std::min((int)full.size(), charsShown()) : (int)full.size();
    std::vector<std::string> rows = wrapText(full, GLUT_BITMAP_HELVETICA_18, (int)tw);
    int left = shown;
    float top = narr ? 68.0f : 56.0f;
    for (size_t r = 0; r < rows.size() && r < 3; r++)
    {
        int n = std::min(left, (int)rows[r].size());
        if (n > 0) text(tx, top - (float)r * 21.0f, rows[r].substr(0, n), GLUT_BITMAP_HELVETICA_18,
                        narr ? Col(0.36f, 0.22f, 0.12f) : Col(0.30f, 0.18f, 0.10f));
        left -= (int)rows[r].size() + 1;
    }
    if (g_on)
    {
        bool hover = inRect(mouseX(), mouseY(), NX1, NY1, NX2, NY2);
        float pulse = 0.5f + 0.5f * std::sin(now() * 5.0f);
        bool done = shown >= (int)full.size();
        rect(NX1, NY1, NX2, NY2, shade(Col(0.45f, 0.17f, 0.15f), hover ? 1.3f : 1.0f + (done ? 0.12f * pulse : 0.0f)));
        textCentered((NX1 + NX2) / 2, NY1 + 9, idx + 1 < g_n ? "NEXT >" : "OK >", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.68f));
        text(PX2 - 92, PY2 - 15, "Space = next", GLUT_BITMAP_HELVETICA_12, Col(0.55f, 0.40f, 0.26f, 0.8f));
        bool hs = inRect(mouseX(), mouseY(), SX1, SY1, SX2, SY2);
        panel(SX1, SY1, SX2, SY2, hs ? Col(0.80f, 0.72f, 0.58f) : Col(0.88f, 0.80f, 0.66f), Col(0.62f, 0.42f, 0.22f));
        textCentered((SX1 + SX2) / 2, SY1 + 8, "SKIP STORY  (S)", GLUT_BITMAP_HELVETICA_12, Col(0.38f, 0.24f, 0.14f));
    }
    glPopMatrix();
}
}
