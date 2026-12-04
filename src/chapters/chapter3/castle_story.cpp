#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "chapters/chapter3/castle_story.h"
#include "chapters/chapter3/castle_characters.h"
#include "chapters/chapter3/castle_dialogue.h"
#include "shared/audio.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle_chara;
using namespace castle_dlg;

namespace castle_story
{
static const Line* g_lines = 0;
static int   g_n = 0, g_i = 0, g_scene = 0, g_finished = 0;
static bool  g_on = false;
static float g_t = 0.0f, g_slide = 0.0f;
// banter
static const Line* g_bl = 0;
static int   g_bn = 0, g_bi = 0, g_bid = 0;
static bool  g_bon = false;
static float g_bt = 0.0f;
static std::vector<int> g_events;

static const float PX1 = 240, PX2 = 940, PY1 = 14, PY2 = 98;
static const float NX1 = 846, NX2 = 932, NY1 = 20, NY2 = 48;
static const float SX1 = 790, SX2 = 936, SY1 = 102, SY2 = 126;      // SKIP STORY pill above the page

void init()
{
    g_on = false; g_bon = false; g_finished = 0; g_slide = 0; g_scene = 0; g_i = 0; g_n = 0; g_lines = 0; g_events.clear();
    setSpeaker(-1);
}

static float cps() { return 42.0f; }

static void beginLine()
{
    g_t = 0.0f;
    setSpeaker(g_lines[g_i].who);
    audio::play(audio::SFX_STORY);
    if (g_lines[g_i].ev) g_events.push_back(g_lines[g_i].ev);
}

void start(int sc)
{
    g_lines = scene(sc, g_n);
    if (!g_lines || g_n == 0) return;
    g_scene = sc; g_i = 0; g_on = true; g_bon = false;
    beginLine();
}

static void beginBanter()
{
    g_bt = 0; setSpeaker(g_bl[g_bi].who);
    audio::play(audio::SFX_STORY);
}
void banter(int id)
{
    if (g_on) return;
    g_bl = castle_dlg::banter(id, g_bn);
    if (!g_bl || g_bn == 0) return;
    g_bid = id; g_bi = 0; g_bon = true;
    beginBanter();
}

bool active() { return g_on; }
bool banterActive() { return g_bon; }
int  currentScene() { return g_scene; }
int  lineIndex() { return g_i; }
int  takeFinished() { int f = g_finished; g_finished = 0; return f; }
int  takeEvent() { if (g_events.empty()) return 0; int e = g_events.front(); g_events.erase(g_events.begin()); return e; }

static int charsShown() { return (int)(g_t * cps()); }

void update(float dt)
{
    if (g_on) g_t += dt;
    if (g_bon)
    {
        g_bt += dt;
        int len = (int)std::strlen(g_bl[g_bi].text);
        if (g_bt > len / cps() + 1.9f)
        {
            if (g_bi + 1 < g_bn) { g_bi++; beginBanter(); }
            else { g_bon = false; setSpeaker(-1); }
        }
    }
    float target = (g_on || g_bon) ? 1.0f : 0.0f;
    g_slide += (target - g_slide) * clamp01(dt * 9.0f);
    if (!g_on && !g_bon && g_slide < 0.02f) g_slide = 0;
}

void advance()
{
    if (g_bon && !g_on)
    {
        int len = (int)std::strlen(g_bl[g_bi].text);
        if ((int)(g_bt * cps()) < len) { g_bt = len / cps() + 0.01f; return; }
        if (g_bi + 1 < g_bn) { g_bi++; beginBanter(); } else { g_bon = false; setSpeaker(-1); }
        return;
    }
    if (!g_on) return;
    int len = (int)std::strlen(g_lines[g_i].text);
    if (charsShown() < len) { g_t = len / cps() + 0.01f; return; }
    audio::play(audio::SFX_NEXT);
    if (g_lines[g_i].evEnd) g_events.push_back(g_lines[g_i].evEnd);
    if (g_i + 1 < g_n) { g_i++; beginLine(); return; }
    g_on = false;
    setSpeaker(-1);
    g_finished = g_scene;
}

void skip()
{
    if (g_bon && !g_on) { g_bon = false; setSpeaker(-1); return; }
    if (!g_on) return;
    // every scripted event of the lines that are being skipped still happens, so nothing is lost
    if (g_lines[g_i].evEnd) g_events.push_back(g_lines[g_i].evEnd);
    for (int j = g_i + 1; j < g_n; j++)
    {
        if (g_lines[j].ev) g_events.push_back(g_lines[j].ev);
        if (g_lines[j].evEnd) g_events.push_back(g_lines[j].evEnd);
    }
    audio::play(audio::SFX_NEXT);
    g_on = false; setSpeaker(-1);
    g_finished = g_scene;
}

bool skipHit(float x, float y) { return g_on && inRect(x, y, SX1, SY1, SX2, SY2); }
bool panelHit(float x, float y) { return (g_on || g_bon) && (inRect(x, y, PX1, PY1, PX2, PY2) || skipHit(x, y)); }
bool click(float x, float y)
{
    if (!panelHit(x, y)) return false;
    if (skipHit(x, y)) { skip(); return true; }
    advance();
    return true;
}

void draw()
{
    if (g_slide < 0.02f) return;
    const Line* l; int idx, n, shownBase;
    bool ban = g_bon && !g_on;
    if (ban) { l = &g_bl[g_bi]; idx = g_bi; n = g_bn; shownBase = (int)(g_bt * cps()); }
    else { if (!g_lines) return; idx = std::min(g_i, g_n - 1); l = &g_lines[idx]; n = g_n; shownBase = charsShown(); }
    float off = (1.0f - smooth(g_slide)) * -120.0f;
    glPushMatrix();
    glTranslatef(0, off, 0);
    paperShadow(4, -4, 0.3f);
    panel(PX1, PY1, PX2, PY2, ban ? Col(0.97f, 0.93f, 0.82f, 0.95f) : Col(0.99f, 0.92f, 0.74f, 0.97f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
    circle(PX1 + 48, 56, 36, Col(0.86f, 0.70f, 0.45f));
    circle(PX1 + 48, 56, 33, Col(1.0f, 0.96f, 0.84f));
    drawPortrait(l->who, PX1 + 48, 56, 30);
    text(PX1 + 96, 80, name(l->who), GLUT_BITMAP_HELVETICA_18, Col(0.62f, 0.30f, 0.14f));

    std::string full = l->text;
    int shown = (g_on || ban) ? std::min((int)full.size(), shownBase) : (int)full.size();
    std::vector<std::string> rows = wrapText(full, GLUT_BITMAP_HELVETICA_18, 500);
    int left = shown;
    for (size_t r = 0; r < rows.size() && r < 3; r++)
    {
        int cnt = std::min(left, (int)rows[r].size());
        if (cnt > 0) text(PX1 + 96, 56 - (float)r * 21.0f, rows[r].substr(0, cnt), GLUT_BITMAP_HELVETICA_18, Col(0.30f, 0.18f, 0.10f));
        left -= (int)rows[r].size() + 1;
    }
    if (g_on)
    {
        bool hover = inRect(mouseX(), mouseY(), NX1, NY1, NX2, NY2);
        float pulse = 0.5f + 0.5f * std::sin(now() * 5.0f);
        bool done = shown >= (int)full.size();
        rect(NX1, NY1, NX2, NY2, shade(Col(0.45f, 0.17f, 0.15f), hover ? 1.3f : 1.0f + (done ? 0.12f * pulse : 0.0f)));
        textCentered((NX1 + NX2) / 2, NY1 + 9, idx + 1 < n ? "NEXT >" : "OK >", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.68f));
        text(PX2 - 92, PY2 - 15, "Space = next", GLUT_BITMAP_HELVETICA_12, Col(0.55f, 0.40f, 0.26f, 0.8f));
        bool hs = inRect(mouseX(), mouseY(), SX1, SY1, SX2, SY2);
        panel(SX1, SY1, SX2, SY2, hs ? Col(0.80f, 0.72f, 0.58f) : Col(0.88f, 0.80f, 0.66f), Col(0.62f, 0.42f, 0.22f));
        textCentered((SX1 + SX2) / 2, SY1 + 8, "SKIP STORY  (S)", GLUT_BITMAP_HELVETICA_12, Col(0.38f, 0.24f, 0.14f));
    }
    else if (ban) text(PX2 - 130, PY2 - 15, "click to skip", GLUT_BITMAP_HELVETICA_12, Col(0.55f, 0.40f, 0.26f, 0.7f));
    glPopMatrix();
}
}
