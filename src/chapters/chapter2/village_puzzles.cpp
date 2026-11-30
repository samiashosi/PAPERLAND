#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>
#include <string>

#include "chapters/chapter2/village_puzzles.h"
#include "chapters/chapter2/village_objects.h"
#include "chapters/chapter2/village_effects.h"
#include "shared/audio.h"
#include "shared/paper.h"

using namespace pl;
using namespace village;

namespace village_pz
{
// ---------- common ----------
static PuzzleId g_open = PZ_NONE;
static float g_openT = 0.0f;       // pop-in
static float g_solvedT = -1.0f;    // >=0 once the open puzzle is solved
static int   g_event = -1;
static float g_shake = 0.0f;       // wrong-answer shake
static std::string g_msg;          // small feedback line
static float g_msgT = 0.0f;
static float g_t = 0.0f;

static const float PX1 = 150, PX2 = 850, PY1 = 110, PY2 = 548;
static const float CLX1 = 764, CLX2 = 838, CLY1 = 506, CLY2 = 538;     // close
static const float RTX1 = 764, RTX2 = 838, RTY1 = 122, RTY2 = 152;     // retry

static void say(const char* m) { g_msg = m; g_msgT = 2.5f; }

// ---------- windmill ----------
static int   wm_idx[4];                 // pitch index 0..3 -> -45,0,45,90
static float wm_cur[4];                 // eased pitch angle
static float wm_wheel = 0.0f, wm_spin = 0.0f;
static const float WM_ANG[4] = { -45.0f, 0.0f, 45.0f, 90.0f };
static const int   WM_GOAL = 1;
static const float WM_HX = 500, WM_HY = 305;

static void wmCenter(int k, float& x, float& y)
{
    float a = (45.0f + 90.0f * k) * PI / 180.0f;
    x = WM_HX + std::cos(a) * 110.0f; y = WM_HY + std::sin(a) * 110.0f;
}
static void wmReset()
{
    static const int init[4] = { 3, 2, 0, 3 };
    for (int i = 0; i < 4; i++) { wm_idx[i] = init[i]; wm_cur[i] = WM_ANG[init[i]]; }
    wm_wheel = 0; wm_spin = 0;
}
static bool wmAligned() { for (int i = 0; i < 4; i++) if (wm_idx[i] != WM_GOAL) return false; return true; }

// ---------- market ----------
static int   mk_order[4];               // fruit type required at step 0..3
static int   mk_step = 0;
static float mk_fly[4];                 // per fruit type: 0 = on shelf, 0..1 flying, 1 = in basket
static bool  mk_in[4];
static int   mk_slotOfFruit[4];         // shelf position of each fruit type
static float mk_bob[4];
static const char* FRUIT[4] = { "Apple", "Pear", "Orange", "Plum" };
static const float SHELF_Y = 330.0f, BASKET_PX = 500.0f, BASKET_PY = 200.0f;

static float shelfX(int slot) { return 340.0f + slot * 107.0f; }

static void mkReset()
{
    // a new order every time, never the shelf order itself
    int perm[4] = { 0, 1, 2, 3 };
    for (int tries = 0; tries < 20; tries++)
    {
        for (int i = 3; i > 0; i--) { int j = rndi(i + 1); int t = perm[i]; perm[i] = perm[j]; perm[j] = t; }
        bool same = true;
        for (int i = 0; i < 4; i++) if (perm[i] != i) same = false;
        if (!same) break;
    }
    for (int i = 0; i < 4; i++) { mk_order[i] = perm[i]; mk_in[i] = false; mk_fly[i] = 0; mk_bob[i] = 0; mk_slotOfFruit[i] = i; }
    mk_step = 0;
}

static void drawFruit(int type, float x, float y, float r, float a)
{
    switch (type)
    {
    case 0:
        circle(x, y, r, Col(0.86f, 0.18f, 0.16f, a));
        circle(x + r * 0.35f, y - r * 0.1f, r * 0.62f, Col(0.93f, 0.28f, 0.22f, a));
        circle(x - r * 0.3f, y + r * 0.3f, r * 0.2f, Col(1.0f, 0.75f, 0.7f, 0.7f * a));
        line(x, y + r * 0.9f, x + r * 0.1f, y + r * 1.3f, 2.0f, Col(0.40f, 0.24f, 0.10f, a));
        leafShape(x + r * 0.1f, y + r * 1.15f, r * 0.7f, r * 0.3f, 25.0f, Col(0.30f, 0.62f, 0.22f, a));
        break;
    case 1:
        circle(x, y - r * 0.25f, r * 0.95f, Col(0.80f, 0.82f, 0.30f, a));
        ellipse(x, y + r * 0.45f, r * 0.58f, r * 0.62f, Col(0.84f, 0.86f, 0.36f, a));
        circle(x + r * 0.3f, y - r * 0.3f, r * 0.45f, Col(0.88f, 0.90f, 0.46f, 0.8f * a));
        line(x, y + r * 0.9f, x + r * 0.08f, y + r * 1.3f, 2.0f, Col(0.40f, 0.24f, 0.10f, a));
        break;
    case 2:
        circle(x, y, r, Col(0.96f, 0.58f, 0.12f, a));
        circle(x + r * 0.3f, y - r * 0.1f, r * 0.6f, Col(1.0f, 0.68f, 0.20f, a));
        for (int i = 0; i < 5; i++) circle(x - r * 0.4f + (i % 3) * r * 0.4f, y + r * 0.1f - (i / 3) * r * 0.5f, r * 0.05f, Col(0.80f, 0.40f, 0.05f, 0.7f * a));
        star(x, y + r * 0.95f, r * 0.2f, r * 0.08f, 5, 0, Col(0.30f, 0.58f, 0.22f, a));
        break;
    default:
        ellipse(x, y, r * 0.92f, r, Col(0.42f, 0.20f, 0.52f, a));
        ellipse(x + r * 0.3f, y - r * 0.1f, r * 0.5f, r * 0.7f, Col(0.52f, 0.30f, 0.62f, a));
        line(x, y + r * 0.9f, x, y - r * 0.5f, 1.2f, Col(0.30f, 0.12f, 0.38f, 0.6f * a));
        circle(x - r * 0.3f, y + r * 0.3f, r * 0.15f, Col(0.85f, 0.7f, 0.9f, 0.6f * a));
        line(x, y + r * 0.95f, x + r * 0.1f, y + r * 1.3f, 2.0f, Col(0.40f, 0.24f, 0.10f, a));
        break;
    }
}

// ---------- fountain ----------
// bits: N=1 E=2 S=4 W=8
static int   fn_base[3][3];             // 5 straight, 3 corner
static int   fn_rot[3][3];
static float fn_cur[3][3];              // eased rotation in quarter turns
static float fn_water[3][3];
static const float GX0 = 365.0f, GY0 = 200.0f, GS = 90.0f;     // grid left / bottom / tile size

static int rotMask(int m, int r) { for (int i = 0; i < (r & 3); i++) m = ((m << 1) & 15) | ((m >> 3) & 1); return m; }
static int maskAt(int row, int col) { return rotMask(fn_base[row][col], fn_rot[row][col]); }
static float tileCX(int col) { return GX0 + col * GS + GS / 2; }
static float tileCY(int row) { return GY0 + (2 - row) * GS + GS / 2; }

static void fnReset()
{
    static const int base[3][3] = { { 5, 3, 3 }, { 5, 3, 3 }, { 3, 5, 5 } };
    static const int rot[3][3]  = { { 0, 0, 1 }, { 2, 3, 1 }, { 0, 3, 1 } };
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++)
    { fn_base[r][c] = base[r][c]; fn_rot[r][c] = rot[r][c]; fn_cur[r][c] = (float)rot[r][c]; fn_water[r][c] = 0; }
}

// follow the water from the tap (left of cell 0,0); returns true when it leaves through the bottom of (2,2)
static bool fnTrace(bool reached[3][3])
{
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) reached[r][c] = false;
    int row = 0, col = 0, entry = 8;                 // entering from the west side
    for (int step = 0; step < 10; step++)
    {
        if (row < 0 || row > 2 || col < 0 || col > 2) return false;
        int m = maskAt(row, col);
        if (!(m & entry)) return false;
        reached[row][col] = true;
        int out = m & ~entry;                        // the other opening
        if (out == 1) { if (row == 0) return false; row--; entry = 4; }
        else if (out == 2) { col++; entry = 8; if (col > 2) return false; }
        else if (out == 4) { if (row == 2 && col == 2) return true; row++; entry = 1; if (row > 2) return false; }
        else if (out == 8) { col--; entry = 2; if (col < 0) return false; }
        else return false;
    }
    return false;
}

// ---------- clock ----------
static const float CK_CX = 500, CK_CY = 357;
static const float SLOT_X[3] = { 462, 542, 505 };
static const float SLOT_Y[3] = { 347, 330, 410 };
static const float SLOT_R[3] = { 38, 30, 26 };
static const float TRAY_X[3] = { 410, 500, 590 }, TRAY_Y = 190, TRAY_R = 30;
static int   ck_sel = -1;
static float ck_place[3];          // 0..1 flight of a gear into its slot (1 = seated)
static float ck_wrong[3];          // shake of a refused gear
static float ck_slotFlash[3];
static float ck_spin = 0.0f;

static void ckReset()
{
    ck_sel = -1; ck_spin = 0;
    for (int i = 0; i < 3; i++) { ck_place[i] = st().slotFilled[i] ? 1.0f : 0.0f; ck_wrong[i] = 0; ck_slotFlash[i] = 0; }
}

// ---------- open / close ----------
void init()
{
    g_open = PZ_NONE; g_openT = 0; g_solvedT = -1; g_event = -1; g_shake = 0; g_msg = ""; g_msgT = 0;
    wmReset(); mkReset(); fnReset(); ckReset();
}

static void resetOpen()
{
    g_solvedT = -1; g_shake = 0; g_msg = ""; g_msgT = 0;
    switch (g_open)
    {
    case PZ_WINDMILL: wmReset(); break;
    case PZ_MARKET:   mkReset(); break;
    case PZ_FOUNTAIN: fnReset(); break;
    case PZ_CLOCK:
        for (int i = 0; i < 3; i++) st().slotFilled[i] = false;
        st().clockRestored = false;
        ckReset();
        break;
    default: break;
    }
}

bool open(PuzzleId id)
{
    State& s = st();
    if (id < 0 || id > PZ_CLOCK) return false;
    if (id <= PZ_FOUNTAIN && s.puzzleDone[id]) return false;     // a solved puzzle never reopens (no second gear)
    if (id == PZ_CLOCK && s.clockRestored) return false;
    g_open = id; g_openT = 0; g_solvedT = -1; g_shake = 0; g_msg = ""; g_msgT = 0;
    if (id == PZ_CLOCK) ckReset();
    else if (id == PZ_WINDMILL) wmReset();
    else if (id == PZ_MARKET) mkReset();
    else fnReset();
    if (id == PZ_CLOCK && !(s.gear[0] && s.gear[1] && s.gear[2])) say("The mechanism needs all three gears.");
    audio::play(audio::SFX_PAGE);
    return true;
}

void close() { g_open = PZ_NONE; g_openT = 0; g_solvedT = -1; ck_sel = -1; }
bool isOpen() { return g_open != PZ_NONE; }
PuzzleId current() { return g_open; }
int takeSolved() { int e = g_event; g_event = -1; return e; }
int testMarketSlot(int step) { return mk_slotOfFruit[mk_order[step & 3]]; }
float rewardX() { return 500.0f; }
float rewardY() { return 330.0f; }
void restart() { if (g_open == PZ_NONE || g_solvedT >= 0) return; resetOpen(); if (g_open == PZ_CLOCK) ckReset(); audio::play(audio::SFX_CLICK); }

static void solve()
{
    if (g_solvedT >= 0) return;
    g_solvedT = 0.0f;
    audio::play(audio::SFX_SUCCESS);
    village_fx::sparkleBurst(500, 330, 60, true);
}

// ---------- update ----------
void update(float dt)
{
    g_t += dt;
    if (g_open == PZ_NONE) return;
    g_openT = clamp01(g_openT + dt / 0.35f);
    if (g_shake > 0) g_shake -= dt;
    if (g_msgT > 0) g_msgT -= dt;

    if (g_open == PZ_WINDMILL)
    {
        for (int i = 0; i < 4; i++) wm_cur[i] += (WM_ANG[wm_idx[i]] - wm_cur[i]) * clamp01(dt * 10.0f);
        if (g_solvedT >= 0) wm_spin = std::min(1.0f, wm_spin + dt * 0.8f);
        wm_wheel += wm_spin * 260.0f * dt;
    }
    else if (g_open == PZ_MARKET)
    {
        for (int i = 0; i < 4; i++)
        {
            if (mk_in[i] && mk_fly[i] < 1.0f) mk_fly[i] = std::min(1.0f, mk_fly[i] + dt / 0.55f);
            if (mk_bob[i] > 0) mk_bob[i] -= dt;
        }
    }
    else if (g_open == PZ_FOUNTAIN)
    {
        bool rc[3][3]; fnTrace(rc);
        for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++)
        {
            fn_cur[r][c] += ((float)fn_rot[r][c] - fn_cur[r][c]) * clamp01(dt * 12.0f);
            float tgt = rc[r][c] ? 1.0f : 0.0f;
            fn_water[r][c] += (tgt - fn_water[r][c]) * clamp01(dt * (tgt > fn_water[r][c] ? 4.0f : 9.0f));
        }
    }
    else if (g_open == PZ_CLOCK)
    {
        int placed = (st().slotFilled[0] ? 1 : 0) + (st().slotFilled[1] ? 1 : 0) + (st().slotFilled[2] ? 1 : 0);
        ck_spin += dt * (20.0f + (placed == 3 ? 90.0f : 0.0f) * clamp01(g_solvedT));
        for (int i = 0; i < 3; i++)
        {
            if (st().slotFilled[i] && ck_place[i] < 1.0f) ck_place[i] = std::min(1.0f, ck_place[i] + dt / 0.45f);
            if (ck_wrong[i] > 0) ck_wrong[i] -= dt;
            if (ck_slotFlash[i] > 0) ck_slotFlash[i] -= dt;
        }
        if (placed == 3 && g_solvedT < 0 && ck_place[0] >= 1 && ck_place[1] >= 1 && ck_place[2] >= 1) solve();
    }

    if (g_solvedT >= 0)
    {
        g_solvedT += dt;
        if (g_solvedT > 2.0f)
        {
            g_event = g_open;
            g_open = PZ_NONE;
            g_solvedT = -1;
        }
    }
}

// ---------- drawing ----------
static void chrome(const char* title, const char* instr)
{
    float k = easeOutBack(g_openT);
    overlay(Col(0.10f, 0.07f, 0.04f, 0.50f * smooth(g_openT)));
    glPushMatrix();
    float sx = (g_shake > 0 ? std::sin(g_shake * 60.0f) * 6.0f * (g_shake / 0.4f) : 0.0f);
    glTranslatef(500 + sx, 329, 0);
    glScalef(0.88f + 0.12f * k, 0.88f + 0.12f * k, 1);
    glTranslatef(-500, -329, 0);
    paperShadow(6, -6, 0.32f);
    panel(PX1, PY1, PX2, PY2, Col(0.99f, 0.93f, 0.77f), Col(0.66f, 0.43f, 0.22f));
    noShadow();
    textCentered(500, 516, title, GLUT_BITMAP_TIMES_ROMAN_24, Col(0.42f, 0.18f, 0.12f));
    textCentered(500, 486, instr, GLUT_BITMAP_HELVETICA_18, Col(0.45f, 0.30f, 0.18f));

    bool hc = inRect(mouseX(), mouseY(), CLX1, CLY1, CLX2, CLY2);
    rect(CLX1, CLY1, CLX2, CLY2, shade(Col(0.45f, 0.17f, 0.15f), hc ? 1.3f : 1.0f));
    textCentered((CLX1 + CLX2) / 2, CLY1 + 11, "Close", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.68f));
    if (g_solvedT < 0)
    {
        bool hr = inRect(mouseX(), mouseY(), RTX1, RTY1, RTX2, RTY2);
        rect(RTX1, RTY1, RTX2, RTY2, shade(Col(0.40f, 0.28f, 0.14f), hr ? 1.3f : 1.0f));
        textCentered((RTX1 + RTX2) / 2, RTY1 + 10, "Retry (R)", GLUT_BITMAP_HELVETICA_12, Col(1.0f, 0.9f, 0.68f));
    }
}

static void chromeEnd()
{
    if (g_msgT > 0)
        textCentered(500, 128, g_msg, GLUT_BITMAP_HELVETICA_18, Col(0.65f, 0.25f, 0.18f, clamp01(g_msgT)));
    if (g_solvedT >= 0)
    {
        float a = easeOutBack(clamp01(g_solvedT / 0.5f));
        glPushMatrix();
        glTranslatef(500, g_open == PZ_MARKET ? 300.0f : 440.0f, 0); glScalef(a, a, 1);
        panel(-170, -22, 170, 22, Col(1.0f, 0.95f, 0.72f, 0.97f), Col(0.85f, 0.60f, 0.15f));
        textCentered(0, -6, "Puzzle solved!", GLUT_BITMAP_HELVETICA_18, Col(0.50f, 0.28f, 0.08f));
        glPopMatrix();
    }
    glPopMatrix();
}

static void drawWindmillPuzzle()
{
    float solvedK = g_solvedT >= 0 ? 1.0f : 0.0f;
    // little tower behind the wheel
    float tw[] = { WM_HX - 46, 160, WM_HX + 46, 160, WM_HX + 26, WM_HY - 8, WM_HX - 26, WM_HY - 8 };
    poly(tw, 4, Col(0.84f, 0.58f, 0.40f));
    rect(WM_HX - 12, 160, WM_HX + 12, 200, Col(0.40f, 0.24f, 0.16f));
    if (solvedK > 0) glow(WM_HX, WM_HY, 200, Col(1.0f, 0.9f, 0.5f, 0.35f));

    glPushMatrix();
    glTranslatef(WM_HX, WM_HY, 0); glRotatef(wm_wheel, 0, 0, 1); glTranslatef(-WM_HX, -WM_HY, 0);
    for (int k = 0; k < 4; k++)
    {
        float cx, cy; wmCenter(k, cx, cy);
        float sp = 45.0f + 90.0f * k;
        bool ok = wm_idx[k] == WM_GOAL;
        // spoke + dashed guide
        line(WM_HX, WM_HY, cx + std::cos(sp * PI / 180) * 60, cy + std::sin(sp * PI / 180) * 60, 7.0f, Col(0.50f, 0.32f, 0.20f));
        for (int d = 0; d < 7; d++)
        {
            float t0 = -60.0f + d * 20.0f;
            line(cx + std::cos(sp * PI / 180) * t0, cy + std::sin(sp * PI / 180) * t0,
                 cx + std::cos(sp * PI / 180) * (t0 + 10), cy + std::sin(sp * PI / 180) * (t0 + 10), 2.0f, Col(0.95f, 0.75f, 0.2f, 0.55f));
        }
        // the sail itself pivots about its centre
        glPushMatrix();
        glTranslatef(cx, cy, 0);
        glRotatef(sp + wm_cur[k], 0, 0, 1);
        paperShadow(3, -3, 0.25f);
        rect(-62, -17, 62, 17, ok ? Col(0.98f, 0.92f, 0.76f) : Col(0.92f, 0.84f, 0.70f));
        noShadow();
        rect(-62, -17, 62, -13, Col(0.60f, 0.38f, 0.24f));
        rect(-62, 13, 62, 17, Col(0.60f, 0.38f, 0.24f));
        for (int i = -2; i <= 2; i++) line(i * 24.0f, -13, i * 24.0f, 13, 1.5f, Col(0.60f, 0.38f, 0.24f, 0.7f));
        tri(40, -13, 62, -13, 62, 13, Col(0.88f, 0.38f, 0.30f, 0.65f));
        glPopMatrix();
        if (ok) { circle(cx, cy, 9, Col(0.35f, 0.72f, 0.30f)); line(cx - 4, cy, cx - 1, cy - 4, 2.5f, Col(1, 1, 1)); line(cx - 1, cy - 4, cx + 5, cy + 4, 2.5f, Col(1, 1, 1)); }
    }
    glPopMatrix();
    circle(WM_HX, WM_HY, 22, Col(0.45f, 0.28f, 0.18f));
    circle(WM_HX, WM_HY, 13, Col(0.86f, 0.64f, 0.26f));
    circle(WM_HX, WM_HY, 5, Col(1.0f, 0.92f, 0.6f));
}

static void drawMarketPuzzle()
{
    // recipe card
    paperShadow(3, -3, 0.25f);
    panel(305, 392, 695, 462, Col(1.0f, 0.97f, 0.86f), Col(0.78f, 0.55f, 0.20f));
    noShadow();
    text(318, 420, "Order:", GLUT_BITMAP_HELVETICA_18, Col(0.50f, 0.30f, 0.14f));
    for (int i = 0; i < 4; i++)
    {
        float x = 420 + i * 70.0f, y = 427;
        bool done = i < mk_step;
        if (i == mk_step) glow(x, y, 34, Col(1.0f, 0.88f, 0.4f, 0.4f + 0.2f * std::sin(g_t * 5)));
        drawFruit(mk_order[i], x, y, 17, done ? 0.4f : 1.0f);
        if (i < 3) tri(x + 30, y + 7, x + 30, y - 7, x + 40, y, Col(0.62f, 0.42f, 0.22, 0.7f));
        if (done) { line(x - 9, y, x - 3, y - 7, 3.0f, Col(0.30f, 0.65f, 0.28)); line(x - 3, y - 7, x + 10, y + 8, 3.0f, Col(0.30f, 0.65f, 0.28)); }
    }
    // shelf
    rect(300, SHELF_Y - 48, 700, SHELF_Y - 34, Col(0.62f, 0.40f, 0.24));
    rect(300, SHELF_Y - 34, 700, SHELF_Y - 30, Col(0.48f, 0.30f, 0.18));
    for (int f = 0; f < 4; f++)
    {
        if (mk_in[f] && mk_fly[f] >= 1.0f) continue;
        float sx = shelfX(mk_slotOfFruit[f]);
        float x = sx, y = SHELF_Y;
        float hop = mk_bob[f] > 0 ? std::fabs(std::sin(mk_bob[f] * 10.0f)) * 10.0f : 0.0f;
        bool hov = !mk_in[f] && g_solvedT < 0 && std::hypot(mouseX() - sx, mouseY() - SHELF_Y) < 40;
        if (mk_in[f])
        {
            float t = easeInOutCubic(mk_fly[f]);
            x = lerp(sx, BASKET_PX - 24 + (mk_step - 1 >= 0 ? 0 : 0), t);
            y = lerp(SHELF_Y, BASKET_PY + 26, t) + std::sin(t * PI) * 70.0f;
        }
        paperShadow(3, -3, 0.25f);
        if (hov) glow(x, y, 46, Col(1.0f, 0.9f, 0.5f, 0.4f));
        drawFruit(f, x, y + hop + (hov ? 3.0f : 0.0f), 30.0f * (hov ? 1.07f : 1.0f), 1.0f);
        noShadow();
        textCentered(sx, SHELF_Y - 74, FRUIT[f], GLUT_BITMAP_HELVETICA_12, Col(0.45f, 0.30f, 0.18));
    }
    // basket
    float bx = BASKET_PX, by = BASKET_PY;
    ellipse(bx, by - 28, 74, 12, Col(0.3f, 0.2f, 0.1f, 0.25f));
    for (int f = 0; f < 4; f++) if (mk_in[f] && mk_fly[f] >= 1.0f)
    {
        int n = 0; for (int q = 0; q < f; q++) if (mk_in[q] && mk_fly[q] >= 1.0f) n++;
        drawFruit(f, bx - 42 + n * 28.0f + (n % 2) * 3, by + 20 + (n % 2) * 6, 21, 1.0f);
    }
    float bw[] = { bx - 70, by + 16, bx + 70, by + 16, bx + 52, by - 30, bx - 52, by - 30 };
    paperShadow(3, -3, 0.25f);
    poly(bw, 4, Col(0.78f, 0.54f, 0.28f));
    noShadow();
    for (int i = -3; i <= 3; i++) line(bx + i * 20.0f, by + 14, bx + i * 15.0f, by - 28, 1.5f, Col(0.55f, 0.35f, 0.16, 0.8f));
    for (int j = 0; j < 3; j++) line(bx - 66 + j * 7, by + 8 - j * 13, bx + 66 - j * 7, by + 8 - j * 13, 1.5f, Col(0.55f, 0.35f, 0.16, 0.8f));
    rect(bx - 74, by + 12, bx + 74, by + 20, Col(0.68f, 0.44f, 0.22));
    if (g_solvedT >= 0) glow(bx, by + 20, 120, Col(1.0f, 0.9f, 0.5f, 0.4f));
}

static void drawFountainPuzzle()
{
    // stone slab
    rect(GX0 - 12, GY0 - 12, GX0 + 3 * GS + 12, GY0 + 3 * GS + 12, Col(0.60f, 0.58f, 0.56));
    // tap on the left + basin below
    float ty = tileCY(0);
    rect(GX0 - 60, ty - 14, GX0 - 12, ty + 14, Col(0.55f, 0.58f, 0.64));
    circle(GX0 - 66, ty, 18, Col(0.70f, 0.74f, 0.80));
    text(GX0 - 98, ty + 28, "Water", GLUT_BITMAP_HELVETICA_12, Col(0.30f, 0.45f, 0.65));
    rect(GX0 - 60, ty - 6, GX0 - 12, ty + 6, Col(0.35f, 0.62f, 0.90));
    float bxx = tileCX(2), byy = GY0 - 30;
    dome(bxx, byy - 14, 38, 30, Col(0.50f, 0.52f, 0.58));
    ellipse(bxx, byy + 6, 40, 11, Col(0.62f, 0.64f, 0.70));
    ellipse(bxx, byy + 6, 32, 7, Col(0.35f + 0.2f * (g_solvedT >= 0), 0.60f, 0.90));
    text(bxx + 46, byy - 4, "Fountain", GLUT_BITMAP_HELVETICA_12, Col(0.30f, 0.45f, 0.65));

    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++)
    {
        float cx = tileCX(c), cy = tileCY(r);
        bool hov = g_solvedT < 0 && inRect(mouseX(), mouseY(), cx - GS / 2, cy - GS / 2, cx + GS / 2, cy + GS / 2);
        paperShadow(2, -2, 0.2f);
        rect(cx - GS / 2 + 3, cy - GS / 2 + 3, cx + GS / 2 - 3, cy + GS / 2 - 3, shade(Col(0.88f, 0.84f, 0.76f), hov ? 1.08f : 1.0f));
        noShadow();
        glPushMatrix();
        glTranslatef(cx, cy, 0);
        glRotatef(-90.0f * fn_cur[r][c], 0, 0, 1);
        int m = fn_base[r][c];
        float w = fn_water[r][c];
        for (int pass = 0; pass < 2; pass++)
        {
            Col col = pass == 0 ? Col(0.46f, 0.44f, 0.42f) : Col(0.30f, 0.62f, 0.92f, w);
            float hw = pass == 0 ? 12.0f : 8.0f;
            if (pass == 1 && w < 0.01f) break;
            // arms of the unrotated base tile (rotation is applied by glRotatef)
            if (m & 1) rect(-hw, 0, hw, GS / 2 - 3, col);
            if (m & 2) rect(0, -hw, GS / 2 - 3, hw, col);
            if (m & 4) rect(-hw, -GS / 2 + 3, hw, 0, col);
            if (m & 8) rect(-GS / 2 + 3, -hw, 0, hw, col);
            circle(0, 0, hw, col);
        }
        glPopMatrix();
    }
    // spill points: the tap into tile (0,0) and tile (2,2) into the basin
    if (fn_water[0][0] > 0.3f) rect(GX0 - 12, ty - 8, GX0 + 6, ty + 8, Col(0.30f, 0.62f, 0.92f, fn_water[0][0]));
    if (fn_water[2][2] > 0.3f) rect(bxx - 8, GY0 - 12, bxx + 8, GY0 + 6, Col(0.30f, 0.62f, 0.92f, fn_water[2][2]));
}

static void drawClockPuzzle()
{
    State& s = st();
    // brass plate
    paperShadow(4, -4, 0.3f);
    circle(CK_CX, CK_CY, 120, Col(0.52f, 0.36f, 0.20));
    noShadow();
    circle(CK_CX, CK_CY, 113, Col(0.86f, 0.74f, 0.50));
    ring(CK_CX, CK_CY, 104, 107, Col(0.62f, 0.45f, 0.22));
    for (int i = 0; i < 12; i++)
    {
        float a = i * 30.0f * PI / 180.0f;
        line(CK_CX + std::cos(a) * 92, CK_CY + std::sin(a) * 92, CK_CX + std::cos(a) * 101, CK_CY + std::sin(a) * 101, 2.0f, Col(0.55f, 0.38f, 0.20));
    }
    // connecting rods hint
    for (int i = 0; i < 3; i++) line(CK_CX, CK_CY, SLOT_X[i], SLOT_Y[i], 3.0f, Col(0.66f, 0.50f, 0.28, 0.6f));
    circle(CK_CX, CK_CY, 9, Col(0.55f, 0.38f, 0.20));

    for (int i = 0; i < 3; i++)
    {
        float x = SLOT_X[i], y = SLOT_Y[i];
        bool hov = g_solvedT < 0 && ck_sel >= 0 && !s.slotFilled[i] && std::hypot(mouseX() - x, mouseY() - y) < SLOT_R[i] + 10;
        // empty socket: dark disc + faint silhouette of the gear that belongs there
        circle(x, y, SLOT_R[i] + 5, Col(0.40f, 0.28f, 0.16, 0.9f));
        village_obj::drawGear(x, y, SLOT_R[i], i, 0, 0.22f + (ck_sel >= 0 ? 0.12f * std::sin(g_t * 5) : 0.0f), false);
        if (hov) glow(x, y, SLOT_R[i] + 26, Col(1.0f, 0.9f, 0.5f, 0.5f));
        if (ck_slotFlash[i] > 0) glow(x, y, SLOT_R[i] + 26, Col(0.95f, 0.25f, 0.2f, 0.55f * (ck_slotFlash[i] / 0.5f)));
        if (s.slotFilled[i])
        {
            float k = easeOutBack(ck_place[i]);
            float rot = ck_spin * (i == 1 ? -1.4f : 1.0f) * (i == 2 ? 0.8f : 1.0f);
            village_obj::drawGear(x, y, SLOT_R[i] * (0.7f + 0.3f * k), i, rot, 1.0f, g_solvedT >= 0);
        }
    }
    // tray
    paperShadow(3, -3, 0.22f);
    panel(335, 148, 665, 236, Col(0.94f, 0.88f, 0.72), Col(0.66f, 0.43f, 0.22));
    noShadow();
    text(345, 220, "Gears", GLUT_BITMAP_HELVETICA_12, Col(0.50f, 0.30f, 0.14));
    for (int i = 0; i < 3; i++)
    {
        float x = TRAY_X[i], y = TRAY_Y;
        if (!s.gear[i]) { village_obj::drawGear(x, y, TRAY_R, i, 0, 0.12f, false); textCentered(x, y - 4, "?", GLUT_BITMAP_HELVETICA_18, Col(0.45f, 0.3f, 0.15, 0.6f)); continue; }
        if (s.slotFilled[i]) continue;
        float dx = ck_wrong[i] > 0 ? std::sin(ck_wrong[i] * 60.0f) * 6.0f : 0.0f;
        bool hov = g_solvedT < 0 && std::hypot(mouseX() - x, mouseY() - y) < TRAY_R + 6;
        bool sel = ck_sel == i;
        if (sel) glow(x, y + 8, 56, Col(1.0f, 0.9f, 0.5f, 0.6f));
        village_obj::drawGear(x + dx, y + (sel ? 12.0f : (hov ? 4.0f : 0.0f)), TRAY_R * (sel ? 1.15f : 1.0f), i, g_t * 15.0f, 1.0f, sel);
    }
}

void draw()
{
    if (g_open == PZ_NONE) return;
    switch (g_open)
    {
    case PZ_WINDMILL:
        chrome("The Windmill Puzzle", "Click each sail until it lines up with its golden guide.");
        drawWindmillPuzzle(); break;
    case PZ_MARKET:
        chrome("The Market Puzzle", "Pick the fruit for the basket in the order shown on the card.");
        drawMarketPuzzle(); break;
    case PZ_FOUNTAIN:
        chrome("The Fountain Puzzle", "Click the stone tiles to turn them and guide the water to the fountain.");
        drawFountainPuzzle(); break;
    default:
        chrome("The Clock Mechanism", "Choose a gear, then click the slot where it belongs.");
        drawClockPuzzle(); break;
    }
    chromeEnd();
}

// ---------- input ----------
void mouseMove(float, float) {}

bool click(float x, float y)
{
    if (g_open == PZ_NONE) return false;
    if (g_openT < 0.85f) return true;
    if (inRect(x, y, CLX1, CLY1, CLX2, CLY2)) { close(); audio::play(audio::SFX_PAGE); return true; }
    if (g_solvedT >= 0) return true;
    if (inRect(x, y, RTX1, RTY1, RTX2, RTY2)) { restart(); return true; }
    State& s = st();

    if (g_open == PZ_WINDMILL)
    {
        for (int k = 0; k < 4; k++)
        {
            float cx, cy; wmCenter(k, cx, cy);
            if (std::hypot(x - cx, y - cy) < 62.0f)
            {
                wm_idx[k] = (wm_idx[k] + 1) & 3;
                audio::play(audio::SFX_MECH);
                if (wmAligned()) solve();
                else if (wm_idx[k] == WM_GOAL) { audio::play(audio::SFX_TICK); }
                break;
            }
        }
    }
    else if (g_open == PZ_MARKET)
    {
        for (int f = 0; f < 4; f++)
        {
            if (mk_in[f]) continue;
            if (std::hypot(x - shelfX(mk_slotOfFruit[f]), y - SHELF_Y) < 40.0f)
            {
                if (mk_order[mk_step] == f)
                {
                    mk_in[f] = true; mk_fly[f] = 0; mk_step++;
                    audio::play(audio::SFX_BOING);
                    if (mk_step >= 4) solve();
                }
                else
                {
                    // wrong fruit: everything goes back and we start the order again
                    g_shake = 0.4f; audio::play(audio::SFX_WRONG);
                    for (int i = 0; i < 4; i++) { mk_in[i] = false; mk_fly[i] = 0; }
                    mk_step = 0; mk_bob[f] = 0.4f;
                    say("Not that one - start the order again.");
                }
                break;
            }
        }
    }
    else if (g_open == PZ_FOUNTAIN)
    {
        for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++)
            if (inRect(x, y, tileCX(c) - GS / 2, tileCY(r) - GS / 2, tileCX(c) + GS / 2, tileCY(r) + GS / 2))
            {
                fn_rot[r][c]++;                                   // cumulative turns; the mask uses (turns & 3)
                audio::play(audio::SFX_MECH);
                bool rc[3][3];
                if (fnTrace(rc)) solve();
                return true;
            }
    }
    else if (g_open == PZ_CLOCK)
    {
        // tray first
        for (int i = 0; i < 3; i++)
        {
            if (!s.gear[i] || s.slotFilled[i]) continue;
            if (std::hypot(x - TRAY_X[i], y - TRAY_Y) < TRAY_R + 8)
            {
                ck_sel = (ck_sel == i) ? -1 : i;
                audio::play(audio::SFX_CLICK);
                return true;
            }
        }
        for (int i = 0; i < 3; i++)
        {
            if (std::hypot(x - SLOT_X[i], y - SLOT_Y[i]) >= SLOT_R[i] + 10) continue;
            if (s.slotFilled[i]) { say("That slot already has its gear."); return true; }
            if (ck_sel < 0) { say(s.gear[0] && s.gear[1] && s.gear[2] ? "Pick a gear from the tray first." : "The mechanism needs all three gears."); return true; }
            if (ck_sel == i)
            {
                s.slotFilled[i] = true; ck_place[i] = 0.0f; ck_sel = -1;
                audio::play(audio::SFX_MECH);
                village_fx::sparkleBurst(SLOT_X[i], SLOT_Y[i], 24, i != 1);
            }
            else
            {
                ck_wrong[ck_sel] = 0.5f; ck_slotFlash[i] = 0.5f; ck_sel = -1;
                audio::play(audio::SFX_WRONG);
                say("That gear doesn't fit there. Look at the shapes.");
            }
            return true;
        }
    }
    return true;
}
}
