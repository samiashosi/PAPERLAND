#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "chapters/chapter3/castle_story.h"
#include "chapters/chapter3/castle_characters.h"
#include "shared/audio.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle_chara;

namespace castle_story
{
struct Line { int who; const char* text; };

static const Line S1[] = {
    { C_FLICK, "Pip, Tock, look! There's a magnificent castle beyond those mountains!" },
    { C_PIP,   "Wow! I wonder who lives there." },
    { C_TOCK,  "It looks very old. Something tells me there's a mystery waiting for us." },
    { C_FLICK, "Then let's find out!" } };
static const Line S2[] = {
    { C_PIP,   "Oh no! The drawbridge is raised!" },
    { C_FLICK, "There must be a way to open it." },
    { C_TOCK,  "Look at the castle windows. They're completely dark!" } };
static const Line S3[] = {
    { C_PIP,    "Look! Something is flying above the castle!" },
    { C_TOCK,   "It's a dragon!" },
    { C_DRAGON, "Do not be afraid, little explorers. I am the guardian of this castle." },
    { C_FLICK,  "Why is the castle so quiet?" },
    { C_DRAGON, "The castle's magic has fallen asleep. Its hidden treasure holds the power to awaken it." },
    { C_PIP,    "Then we must find the treasure!" } };
static const Line S4a[] = {
    { C_TOCK,  "Wait! I can see something behind those rocks!" },
    { C_PIP,   "It's a treasure chest!" },
    { C_FLICK, "Maybe this is what the dragon was talking about." } };
static const Line S4b[] = {
    { C_PIP,   "Look at that beautiful golden light!" },
    { C_TOCK,  "We found it! The castle's hidden treasure!" },
    { C_FLICK, "Something magical is happening!" } };
static const Line S5[] = {
    { C_DRAGON, "You have awakened the castle's magic!" },
    { C_PIP,    "The whole castle is glowing!" },
    { C_TOCK,   "We did it! The magic has returned!" },
    { C_FLICK,  "What an incredible adventure!" } };
static const Line S6[] = {
    { C_PIP,    "Look! What's that glowing circle?" },
    { C_TOCK,   "It looks like a magical portal!" },
    { C_FLICK,  "Another mystery waiting to be discovered!" },
    { C_DRAGON, "Every adventure leaves a little magic behind." } };

static const Line* g_lines = 0;
static int   g_n = 0, g_i = 0, g_scene = 0, g_finished = 0;
static bool  g_on = false;
static float g_t = 0.0f, g_slide = 0.0f;

static const float PX1 = 240, PX2 = 940, PY1 = 14, PY2 = 98;
static const float NX1 = 846, NX2 = 932, NY1 = 20, NY2 = 48;

void init() { g_on = false; g_finished = 0; g_slide = 0; g_scene = 0; g_i = 0; g_n = 0; g_lines = 0; setSpeaker(-1); }

static float cps() { return 42.0f; }

static void beginLine()
{
    g_t = 0.0f;
    setSpeaker(g_lines[g_i].who);
    audio::play(audio::SFX_STORY);
}

void start(int scene)
{
    switch (scene)
    {
    case S_JOURNEY:      g_lines = S1;  g_n = (int)(sizeof(S1) / sizeof(S1[0])); break;
    case S_ENTRANCE:     g_lines = S2;  g_n = (int)(sizeof(S2) / sizeof(S2[0])); break;
    case S_DRAGON:       g_lines = S3;  g_n = (int)(sizeof(S3) / sizeof(S3[0])); break;
    case S_CHEST_FOUND:  g_lines = S4a; g_n = (int)(sizeof(S4a) / sizeof(S4a[0])); break;
    case S_CHEST_OPENED: g_lines = S4b; g_n = (int)(sizeof(S4b) / sizeof(S4b[0])); break;
    case S_AWAKENING:    g_lines = S5;  g_n = (int)(sizeof(S5) / sizeof(S5[0])); break;
    case S_PORTAL:       g_lines = S6;  g_n = (int)(sizeof(S6) / sizeof(S6[0])); break;
    default: return;
    }
    g_scene = scene; g_i = 0; g_on = true;
    beginLine();
}

bool active() { return g_on; }
int  currentScene() { return g_scene; }
int  lineIndex() { return g_i; }
int  takeFinished() { int f = g_finished; g_finished = 0; return f; }

static int charsShown() { return (int)(g_t * cps()); }

void update(float dt)
{
    if (g_on) g_t += dt;
    g_slide += ((g_on ? 1.0f : 0.0f) - g_slide) * clamp01(dt * 9.0f);
    if (!g_on && g_slide < 0.02f) g_slide = 0;
}

void advance()
{
    if (!g_on) return;
    int len = (int)std::strlen(g_lines[g_i].text);
    if (charsShown() < len) { g_t = len / cps() + 0.01f; return; }
    audio::play(audio::SFX_NEXT);
    if (g_i + 1 < g_n) { g_i++; beginLine(); return; }
    g_on = false;
    setSpeaker(-1);
    g_finished = g_scene;
}

bool panelHit(float x, float y) { return g_on && inRect(x, y, PX1, PY1, PX2, PY2); }
bool click(float x, float y)
{
    if (!panelHit(x, y)) return false;
    advance();
    return true;
}

void draw()
{
    if (g_slide < 0.02f || !g_lines) return;
    int idx = std::min(g_i, g_n - 1);
    const Line& l = g_lines[idx];
    float off = (1.0f - smooth(g_slide)) * -120.0f;
    glPushMatrix();
    glTranslatef(0, off, 0);
    paperShadow(4, -4, 0.3f);
    panel(PX1, PY1, PX2, PY2, Col(0.99f, 0.92f, 0.74f, 0.97f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
    circle(PX1 + 48, 56, 36, Col(0.86f, 0.70f, 0.45f));
    circle(PX1 + 48, 56, 33, Col(1.0f, 0.96f, 0.84f));
    drawPortrait(l.who, PX1 + 48, 56, 30);
    text(PX1 + 96, 80, name(l.who), GLUT_BITMAP_HELVETICA_18, Col(0.62f, 0.30f, 0.14f));

    std::string full = l.text;
    int shown = g_on ? std::min((int)full.size(), charsShown()) : (int)full.size();
    std::vector<std::string> rows = wrapText(full, GLUT_BITMAP_HELVETICA_18, 500);
    int left = shown;
    for (size_t r = 0; r < rows.size() && r < 3; r++)
    {
        int n = std::min(left, (int)rows[r].size());
        if (n > 0) text(PX1 + 96, 56 - (float)r * 21.0f, rows[r].substr(0, n), GLUT_BITMAP_HELVETICA_18, Col(0.30f, 0.18f, 0.10f));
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
    }
    glPopMatrix();
}
}
