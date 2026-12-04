#include <GL/freeglut.h>
#include <cmath>
#include <vector>

#include "chapters/chapter3/castle_puzzles.h"
#include "chapters/chapter3/castle_layout.h"
#include "chapters/chapter3/castle_objects.h"
#include "chapters/chapter3/castle_state.h"
#include "shared/audio.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle;

namespace castle_pz
{
static std::vector<int> g_events;
static void post(int e) { g_events.push_back(e); }
int takeEvent() { if (g_events.empty()) return 0; int e = g_events.front(); g_events.erase(g_events.begin()); return e; }

static float g_t = 0.0f;
static int g_hintLvl[5];

// ---- puzzle 1 ----
static bool  p1_active, p1_solved;
static int   p1_wrong;
static float p1_shake[3], p1_t;           // p1_t: time since solved

// ---- puzzle 2 ----
static bool  p2_found[3], p2_open, p2_solved;
static int   p2_pool[3], p2_slot[3], p2_sel;
static float p2_wrongT, p2_solvedT, p2_shakeT;

// ---- puzzle 3 ----
static int   p3_state[3], p3_turns[3];
static bool  p3_locked[3];
static float p3_ang[3], p3_kick[3];
static int   p3_mir[2];
static float p3_wave[2];
static bool  p3_gearsDone, p3_charged, p3_penLocked, p3_mechOn, p3_solvedPosted;
static float p3_penPhase, p3_penSpeed, p3_penFreeze, p3_penSnap, p3_mechT, p3_charge;
static const int TARGET[3] = { 3, 6, 2 };
static const float PEN_ZONE = 17.0f, PEN_HALF = 7.5f, PEN_AMP = 36.0f;

// ---- final ----
static bool  sy_on;
static float sy_vis, sy_wrong[3];
static bool  sy_lit[3];
static int   sy_count;
static float sy_done;

void init()
{
    g_events.clear(); g_t = 0;
    for (int i = 0; i < 5; i++) g_hintLvl[i] = 0;
    p1_active = p1_solved = false; p1_wrong = 0; p1_t = 0;
    for (int i = 0; i < 3; i++) { p1_shake[i] = 0; p2_found[i] = false; p3_state[i] = 0; p3_turns[i] = 0; p3_locked[i] = false; p3_ang[i] = 0; p3_kick[i] = 0; sy_lit[i] = false; sy_wrong[i] = 0; }
    p2_open = p2_solved = false; p2_sel = -1; p2_wrongT = p2_solvedT = p2_shakeT = 0;
    static const int pool[3] = { 2, 0, 1 };
    for (int i = 0; i < 3; i++) { p2_pool[i] = pool[i]; p2_slot[i] = -1; }
    p3_mir[0] = 2; p3_mir[1] = 1; p3_wave[0] = p3_wave[1] = 0;
    p3_gearsDone = p3_charged = p3_penLocked = p3_mechOn = p3_solvedPosted = false;
    p3_penPhase = 0.6f; p3_penSpeed = 1.0f; p3_penFreeze = 0; p3_penSnap = 0; p3_mechT = 0; p3_charge = 0;
    sy_on = false; sy_vis = 0; sy_count = 0; sy_done = 0;
}

const char* hint(int puzzle)
{
    int& l = g_hintLvl[puzzle];
    int lv = l < 2 ? l : 2; l++;
    switch (puzzle)
    {
    case 1:
        { static const char* h[] = { "Hint: the riddle describes something that opens in the sunlight.",
                                     "Hint: which painting shows something waking up when the sun appears?",
                                     "Hint: try the painting of the flower opening in the sunlight." }; return h[lv]; }
    case 2:
        { static const char* h[] = { "Hint: click the three glowing floating books to read their clues.",
                                     "Hint: something must be built before a dragon can land on it.",
                                     "Hint: the castle was built first, then the dragon arrived, then the story disappeared." }; return h[lv]; }
    case 3:
        {
            switch (p3Step())
            {
            case P3_GEARS: { static const char* h[] = { "Hint: turn each gear until its notch meets the golden mark. Begin with the left gear.",
                                                        "Hint: every click turns a gear one step. A gear locks when its notch is on the mark.",
                                                        "Hint: the left gear needs 3 turns, the middle 6, the right 2." }; return h[lv]; }
            case P3_MIRRORS: { static const char* h[] = { "Hint: the light must travel from the lantern, up the mirrors and into the glowing orb.",
                                                          "Hint: both mirrors should lean like a slash: '/'. Click them to turn them.",
                                                          "Hint: the lower mirror needs 2 clicks, the upper one 3." }; return h[lv]; }
            case P3_PENDULUM: return "Hint: click the pendulum while it swings through the green mark.";
            default: return "Hint: everything is ready. Click the glowing mechanism.";
            }
        }
    default:
        return "Hint: touch the symbols in order: the heart, then the flower, then the key.";
    }
}

// ============================================================
// Puzzle 1
// ============================================================
void p1Activate(bool on) { p1_active = on && !p1_solved; }
bool p1Active() { return p1_active; }
bool p1Solved() { return p1_solved; }
int  p1Wrong() { return p1_wrong; }
float p1Shake(int i) { return p1_shake[i]; }
float p1Rotate() { return p1_solved ? 360.0f * smooth(clamp01(p1_t / 1.3f)) : 0.0f; }
float p1Open() { return p1_solved ? smooth(clamp01((p1_t - 1.0f) / 1.0f)) : 0.0f; }

int p1Choose(int idx)
{
    if (!p1_active || p1_solved) return -1;
    if (idx == 2)
    {
        p1_solved = true; p1_active = false; p1_t = 0;
        audio::play(audio::SFX_FOUND);
        return 1;
    }
    p1_wrong++; p1_shake[idx] = 1.0f;
    audio::play(audio::SFX_WRONG);
    return 0;
}

// ============================================================
// Puzzle 2
// ============================================================
void p2Clue(int i) { if (i >= 0 && i < 3) p2_found[i] = true; }
bool p2ClueFound(int i) { return p2_found[i]; }
const char* p2ClueText(int i)
{
    static const char* c[] = { "\"The dragon landed upon towers that already stood.\"",
                               "\"When the last page vanished, the dragon was already guarding the walls.\"",
                               "\"A story can only disappear after it has been told.\"" };
    return c[i];
}
void p2Open() { if (!p2_solved) { p2_open = true; p2_sel = -1; } }
void p2Close() { p2_open = false; p2_sel = -1; }
bool p2IsOpen() { return p2_open; }
bool p2Solved() { return p2_solved; }
float p2BookGlow() { return p2_solved ? 1.0f : 0.0f; }

static const float PX1 = 160, PX2 = 840, PY1 = 130, PY2 = 550;
static float poolX(int i) { return 300.0f + i * 200.0f; }
static const float POOL_Y = 255, SLOT_Y = 410, CW = 132, CH = 132;

static void drawCard(int id, float x, float y, float w, float h, bool hl, float shake)
{
    glPushMatrix(); glTranslatef(x + std::sin(g_t * 40) * 4 * shake, y, 0);
    if (hl) glow(0, 0, w * 0.9f, Col(1.0f, 0.9f, 0.5f, 0.5f));
    paperShadow(3, -3, 0.3f);
    roundRect(-w / 2, -h / 2, w / 2, h / 2, 6, hl ? Col(1.0f, 0.98f, 0.85f) : Col(1.0f, 0.95f, 0.80f));
    noShadow();
    rect(-w / 2 + 8, -h / 2 + 26, w / 2 - 8, h / 2 - 8, id == 0 ? Col(0.78f, 0.85f, 0.98f) : (id == 1 ? Col(0.32f, 0.26f, 0.55f) : Col(0.97f, 0.94f, 0.86f)));
    if (id == 0)
    {
        rect(-34, -16, 34, 14, Col(0.78f, 0.70f, 0.66f)); rect(-40, -16, -24, 34, Col(0.72f, 0.64f, 0.62f)); rect(24, -16, 40, 34, Col(0.72f, 0.64f, 0.62f));
        tri(-44, 34, -20, 34, -32, 56, Col(0.9f, 0.4f, 0.6f)); tri(20, 34, 44, 34, 32, 56, Col(0.6f, 0.42f, 0.9f));
        dome(0, -16, 9, 14, Col(0.2f, 0.12f, 0.25f));
        rect(-w / 2 + 8, -h / 2 + 26, w / 2 - 8, -h / 2 + 34, Col(0.5f, 0.75f, 0.45f));
    }
    else if (id == 1)
    {
        glow(-20, 18, 30, Col(1.0f, 0.95f, 0.7f, 0.5f));
        ellipse(0, 4, 30, 15, Col(0.30f, 0.72f, 0.62f)); circle(32, 14, 11, Col(0.30f, 0.72f, 0.62f));
        tri(-8, 12, 18, 14, 2, 46, Col(0.95f, 0.55f, 0.80f)); tri(-30, 4, -54, 14, -30, -2, Col(0.30f, 0.72f, 0.62f));
        circle(35, 17, 2.2f, Col(1.0f, 0.9f, 0.4f));
    }
    else
    {
        for (int i = 0; i < 4; i++) line(-34, 24 - i * 14, 34 - i * 16, 24 - i * 14, 2.0f, Col(0.55f, 0.4f, 0.25f, 0.65f - i * 0.15f));
        textCentered(0, -18, "?", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.6f, 0.45f, 0.3f, 0.8f));
    }
    static const char* cap[] = { "The castle was built", "The dragon arrived", "The story disappeared" };
    textCentered(0, -h / 2 + 10, cap[id], GLUT_BITMAP_HELVETICA_12, Col(0.42f, 0.25f, 0.12f));
    glPopMatrix();
}

void p2Draw()
{
    if (!p2_open) return;
    overlay(Col(0.06f, 0.04f, 0.12f, 0.55f));
    paperShadow(6, -6, 0.35f);
    panel(PX1, PY1, PX2, PY2, Col(0.99f, 0.93f, 0.76f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
    textCentered(500, 522, "Reconstruct the Forgotten Story", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.42f, 0.18f, 0.12f));
    textCentered(500, 504, "Click a page, then click where it belongs in the story.  First event on the left.", GLUT_BITMAP_HELVETICA_12, Col(0.5f, 0.34f, 0.2f));
    // close button
    bool hv = inRect(mouseX(), mouseY(), 800, 520, 832, 546);
    rect(800, 520, 832, 546, shade(Col(0.45f, 0.17f, 0.15f), hv ? 1.3f : 1.0f));
    textCentered(816, 527, "X", GLUT_BITMAP_HELVETICA_18, Col(1.0f, 0.9f, 0.68f));
    // slots
    static const char* lab[] = { "FIRST", "THEN", "LAST" };
    for (int i = 0; i < 3; i++)
    {
        float x = poolX(i);
        if (p2_slot[i] < 0)
        {
            roundRect(x - CW / 2, SLOT_Y - CH / 2, x + CW / 2, SLOT_Y + CH / 2, 6, Col(0.88f, 0.78f, 0.58, 0.8f));
            textCentered(x, SLOT_Y - 4, lab[i], GLUT_BITMAP_HELVETICA_18, Col(0.55f, 0.4f, 0.25f, 0.7f));
            if (p2_sel >= 0) glow(x, SLOT_Y, 60, Col(1.0f, 0.9f, 0.5f, 0.2f + 0.1f * std::sin(g_t * 6)));
        }
        else drawCard(p2_slot[i], x, SLOT_Y, CW, CH, p2_solved, p2_wrongT > 0 ? p2_shakeT : 0);
        textCentered(x, SLOT_Y + CH / 2 + 8, lab[i], GLUT_BITMAP_HELVETICA_12, Col(0.5f, 0.34f, 0.2f));
    }
    // pool
    for (int i = 0; i < 3; i++)
        if (p2_pool[i] >= 0) drawCard(p2_pool[i], poolX(i), POOL_Y + (p2_sel == i ? 8 : 0), CW, CH, p2_sel == i, 0);
    // clues
    text(184, 168, "Clues from the floating books:", GLUT_BITMAP_HELVETICA_12, Col(0.5f, 0.34f, 0.2f));
    for (int i = 0; i < 3; i++)
        text(184, 152 - i * 15, p2_found[i] ? p2ClueText(i) : "???  (find the glowing floating books in the library)", GLUT_BITMAP_HELVETICA_12,
             p2_found[i] ? Col(0.35f, 0.2f, 0.1f) : Col(0.6f, 0.5f, 0.4f, 0.8f));
}

static void p2Check()
{
    for (int i = 0; i < 3; i++) if (p2_slot[i] < 0) return;
    if (p2_slot[0] == 0 && p2_slot[1] == 1 && p2_slot[2] == 2)
    {
        p2_solved = true; p2_solvedT = 0; audio::play(audio::SFX_SUCCESS);
    }
    else { p2_wrongT = 1.3f; audio::play(audio::SFX_WRONG); post(PZ_P2_WRONG); }
}

bool p2Click(float x, float y)
{
    if (!p2_open) return false;
    if (p2_solved || p2_wrongT > 0) return true;
    if (inRect(x, y, 800, 520, 832, 546)) { p2Close(); return true; }
    // pool
    for (int i = 0; i < 3; i++)
        if (p2_pool[i] >= 0 && inRect(x, y, poolX(i) - CW / 2, POOL_Y - CH / 2, poolX(i) + CW / 2, POOL_Y + CH / 2))
        { p2_sel = (p2_sel == i) ? -1 : i; audio::play(audio::SFX_CLICK); return true; }
    // slots
    for (int i = 0; i < 3; i++)
        if (inRect(x, y, poolX(i) - CW / 2, SLOT_Y - CH / 2, poolX(i) + CW / 2, SLOT_Y + CH / 2))
        {
            audio::play(audio::SFX_CLICK);
            int back = p2_slot[i];
            if (p2_sel >= 0)
            {
                p2_slot[i] = p2_pool[p2_sel]; p2_pool[p2_sel] = back;       // place (swap if occupied)
                p2_sel = -1;
                p2Check();
            }
            else if (back >= 0)
            {
                for (int k = 0; k < 3; k++) if (p2_pool[k] < 0) { p2_pool[k] = back; p2_slot[i] = -1; break; }
            }
            return true;
        }
    return true;
}

// ============================================================
// Puzzle 3
// ============================================================
int  p3Step()
{
    if (p3_mechOn) return P3_DONE;
    if (!p3_gearsDone) return P3_GEARS;
    if (!p3_charged) return P3_MIRRORS;
    if (!p3_penLocked) return P3_PENDULUM;
    return P3_MECH;
}
bool p3GearAligned(int i) { return ((p3_turns[i] % 8) + 8) % 8 == TARGET[i]; }
float p3GearAngle(int i) { return p3_ang[i]; }
float p3GearTarget(int i) { return TARGET[i] * 45.0f; }
float p3GearKick(int i) { return p3_kick[i]; }
float p3Gears() { int n = 0; for (int i = 0; i < 3; i++) if (p3_locked[i]) n++; return n / 3.0f; }
int  p3MirrorState(int i) { return p3_mir[i]; }
float p3MirrorWave(int i) { return p3_wave[i]; }
bool p3BeamOn() { return p3_gearsDone; }
float p3PendulumAngle() { return PEN_AMP * std::sin(p3_penPhase) + 0; }
bool p3PendulumLocked() { return p3_penLocked; }
float p3ZoneAngle() { return PEN_ZONE; }
float p3ZoneHalf() { return PEN_HALF; }
float p3MechGlow() { return p3_mechOn ? 1.0f : (p3_charged ? 0.65f + 0.2f * std::sin(g_t * 4) : 0.15f); }
float p3Door() { return p3_mechOn ? smooth(clamp01((p3_mechT - 0.8f) / 1.2f)) : 0.0f; }
float p3Tilt()
{
    if (p3_mechOn) return (1.0f - smooth(clamp01(p3_mechT / 1.6f))) * -5.0f + std::sin(p3_mechT * 14) * 3.0f * (1.0f - clamp01(p3_mechT / 1.6f));
    return -5.0f + std::sin(g_t * 0.7f) * 0.8f;
}

int p3Gear(int i)
{
    if (i > 0 && !p3_locked[i - 1]) return -1;
    if (p3_locked[i]) return 0;
    p3_turns[i]++; p3_kick[i] = 1.0f;
    audio::play(audio::SFX_MECH);
    if (p3GearAligned(i))
    {
        p3_locked[i] = true;
        audio::play(audio::SFX_TICK);
        if (p3_locked[0] && p3_locked[1] && p3_locked[2]) { p3_gearsDone = true; post(PZ_P3_GEARS); }
    }
    return 1;
}

int p3Beam(float* xy)
{
    struct O { float x, y; int type; };
    O objs[3] = { { MIRROR_X[0], MIRROR_Y[0], 0 }, { MIRROR_X[1], MIRROR_Y[1], 1 }, { MECH_X, MECH_Y, 2 } };
    float x = LANTERN_X, y = LANTERN_Y, dx = 1, dy = 0;
    int n = 0;
    xy[n * 2] = x; xy[n * 2 + 1] = y; n++;
    for (int iter = 0; iter < 5; iter++)
    {
        int best = -1; float bd = 1e9f;
        for (int k = 0; k < 3; k++)
        {
            float d = -1;
            if (dx != 0 && std::fabs(objs[k].y - y) < 2 && (objs[k].x - x) * dx > 2) d = std::fabs(objs[k].x - x);
            else if (dy != 0 && std::fabs(objs[k].x - x) < 2 && (objs[k].y - y) * dy > 2) d = std::fabs(objs[k].y - y);
            if (d > 0 && d < bd) { bd = d; best = k; }
        }
        if (best < 0)
        {
            float ex = dx > 0 ? R : (dx < 0 ? L : x), ey = dy > 0 ? T : (dy < 0 ? FLOOR_TOP : y);
            xy[n * 2] = ex; xy[n * 2 + 1] = ey; n++;
            return n;
        }
        x = objs[best].x; y = objs[best].y;
        xy[n * 2] = x; xy[n * 2 + 1] = y; n++;
        if (objs[best].type == 2) return n;
        int st2 = p3_mir[objs[best].type];
        if (st2 == 0) { float t = dx; dx = dy; dy = t; }
        else if (st2 == 2) { float t = dx; dx = -dy; dy = -t; }
    }
    return n;
}
bool p3BeamHitsMech()
{
    if (!p3_gearsDone) return false;
    float xy[16]; int n = p3Beam(xy);
    return std::fabs(xy[(n - 1) * 2] - MECH_X) < 2 && std::fabs(xy[(n - 1) * 2 + 1] - MECH_Y) < 2;
}

int p3Mirror(int i)
{
    if (!p3_gearsDone || p3_charged) return -1;
    p3_mir[i] = (p3_mir[i] + 1) % 4; p3_wave[i] = 1.4f;
    audio::play(audio::SFX_CLICK);
    if (p3BeamHitsMech()) { p3_charged = true; audio::play(audio::SFX_ALLFOUND); post(PZ_P3_CHARGED); }
    return 1;
}

int p3Pendulum()
{
    if (!p3_charged)
    {
        p3_penSpeed = std::min(2.6f, p3_penSpeed + 0.6f);               // hidden surprise: it swings faster
        audio::play(audio::SFX_WHIRR);
        return 2;
    }
    if (p3_penLocked) return 1;
    float a = p3PendulumAngle();
    if (std::fabs(a - PEN_ZONE) <= PEN_HALF)
    {
        p3_penLocked = true; p3_penSnap = 1.0f;
        audio::play(audio::SFX_FOUND);
        return 1;
    }
    p3_penFreeze = 0.7f;
    audio::play(audio::SFX_WRONG);
    return 0;
}

int p3Mech()
{
    if (!p3_penLocked) return -1;
    if (p3_mechOn) return 1;
    p3_mechOn = true; p3_mechT = 0;
    audio::play(audio::SFX_RESTORE);
    return 1;
}

void drawStepsHud()
{
    int cur = p3Step();
    static const char* nm[] = { "1  Gears", "2  Mirrors", "3  Pendulum", "4  Mechanism" };
    paperShadow(3, -3, 0.25f);
    panel(74, 458, 238, 578, Col(0.99f, 0.91f, 0.72f, 0.95f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
    text(88, 558, "Tower Mechanism", GLUT_BITMAP_HELVETICA_12, Col(0.42f, 0.23f, 0.12f));
    for (int i = 0; i < 4; i++)
    {
        bool done = i < cur || cur == P3_DONE, now = i == cur;
        float y = 534 - i * 22;
        circle(94, y + 4, 7, done ? Col(0.35f, 0.7f, 0.4f) : (now ? Col(1.0f, 0.82f, 0.3f) : Col(0.8f, 0.72f, 0.6f)));
        if (done) { float c[6] = { 90, y + 4, 93, y + 1, 99, y + 8 }; ribbon(c, 3, 2.0f, Col(1, 1, 1)); }
        text(108, y, nm[i], GLUT_BITMAP_HELVETICA_12, now ? Col(0.4f, 0.2f, 0.08f) : Col(0.55f, 0.42f, 0.3f));
    }
}

// ============================================================
// Final: three symbols
// ============================================================
void symShow(bool on) { sy_on = on; }
float symVisible() { return sy_vis; }
bool symLit(int i) { return sy_lit[i]; }
int symNext() { return sy_count; }
int symCount() { return sy_count; }
float symWrong(int i) { return sy_wrong[i]; }
int symClick(int i)
{
    if (sy_vis < 0.8f || sy_count >= 3) return -1;
    if (i != sy_count) { sy_wrong[i] = 1.0f; audio::play(audio::SFX_WRONG); return 0; }
    sy_lit[i] = true; sy_count++;
    audio::play(audio::SFX_SPARKLE);
    if (sy_count == 3) sy_done = 0.001f;
    return 1;
}

// ============================================================
void update(float dt)
{
    g_t += dt;
    for (int i = 0; i < 3; i++)
    {
        if (p1_shake[i] > 0) p1_shake[i] = std::max(0.0f, p1_shake[i] - dt * 2.0f);
        if (p3_kick[i] > 0) p3_kick[i] = std::max(0.0f, p3_kick[i] - dt * 3.0f);
        float tgt = p3_turns[i] * 45.0f;
        p3_ang[i] += (tgt - p3_ang[i]) * clamp01(dt * 9.0f);
        if (sy_wrong[i] > 0) sy_wrong[i] = std::max(0.0f, sy_wrong[i] - dt * 2.0f);
    }
    for (int i = 0; i < 2; i++) if (p3_wave[i] > 0) p3_wave[i] = std::max(0.0f, p3_wave[i] - dt);
    if (p1_solved)
    {
        float before = p1_t; p1_t += dt;
        if (before < 2.4f && p1_t >= 2.4f) post(PZ_P1_SOLVED);
    }
    if (p2_wrongT > 0)
    {
        p2_wrongT -= dt; p2_shakeT = 1.0f;
        if (p2_wrongT <= 0)
        {
            for (int i = 0; i < 3; i++) if (p2_slot[i] >= 0)
                for (int k = 0; k < 3; k++) if (p2_pool[k] < 0) { p2_pool[k] = p2_slot[i]; p2_slot[i] = -1; break; }
        }
    }
    if (p2_solved)
    {
        float before = p2_solvedT; p2_solvedT += dt;
        if (before < 1.8f && p2_solvedT >= 1.8f) { p2_open = false; post(PZ_P2_SOLVED); }
    }
    // pendulum
    if (p3_penFreeze > 0) p3_penFreeze -= dt;
    else if (!p3_penLocked)
    {
        p3_penPhase += dt * 1.85f * p3_penSpeed;
        if (p3_penSpeed > 1.0f && !p3_charged) p3_penSpeed = std::max(1.0f, p3_penSpeed - dt * 0.35f);
    }
    if (p3_mechOn)
    {
        float before = p3_mechT; p3_mechT += dt;
        if (before < 2.4f && p3_mechT >= 2.4f && !p3_solvedPosted) { p3_solvedPosted = true; post(PZ_P3_SOLVED); }
    }
    if (sy_on) sy_vis = std::min(1.0f, sy_vis + dt * 1.2f);
    if (sy_done > 0) { sy_done += dt; if (sy_done > 1.3f) { sy_done = -1; post(PZ_SYMBOLS_DONE); } }
}
}
