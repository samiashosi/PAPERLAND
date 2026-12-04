// ============================================================
// chapter3.cpp - the director of Chapter 3: The Magical Castle
//                "The Castle That Lost Its Story"
//
// Phase machine (castle_state.h):
//   CASTLE_UNFOLDING -> CASTLE_EXTERIOR -> HALL_OF_IMPOSSIBLE_THINGS ->
//   LIBRARY_OF_LOST_MEMORIES -> UPSIDE_DOWN_TOWER -> FINAL_PAGE ->
//   DRAGON_REVELATION -> CASTLE_TRANSFORMATION -> CHAPTER_COMPLETED ->
//   PAPERLAND_CLOSING
// The four environments can be revisited at any time; puzzle progress
// lives in castle_puzzles / castle_state, so nothing is lost when the
// player walks between rooms.  Everything is time based on pl::dt().
// ============================================================
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "chapters/chapter3/chapter3.h"
#include "chapters/chapter3/castle_characters.h"
#include "chapters/chapter3/castle_dialogue.h"
#include "chapters/chapter3/castle_effects.h"
#include "chapters/chapter3/castle_environment.h"
#include "chapters/chapter3/castle_finale.h"
#include "chapters/chapter3/castle_interactions.h"
#include "chapters/chapter3/castle_layout.h"
#include "chapters/chapter3/castle_objects.h"
#include "chapters/chapter3/castle_puzzles.h"
#include "chapters/chapter3/castle_rooms.h"
#include "chapters/chapter3/castle_state.h"
#include "chapters/chapter3/castle_story.h"
#include "shared/audio.h"
#include "shared/book_animation.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle;
using namespace castle_chara;

// ------------------------------------------------------------
// director state
// ------------------------------------------------------------
static bool  g_complete = false, g_closeStarted = false, g_skipChain = false;
static int   g_step = 0;
static bool  g_fast = false;
static bool  g_heroesIn = false;
static float g_idle = 0.0f, g_zoomT = 0.0f, g_banterCd = 0.0f;

// room transition (a page turning)
static float g_wipe = -1.0f;
static int   g_wipeTo = RM_EXTERIOR, g_wipeKind = 0;      // kind: 0 normal, 1 to the final page, 2 castle transformation
static bool  g_wipeSwitched = false;

// intros that wait for the heroes to arrive
static int   g_pendingIntro = 0;
static float g_introDelay = 0.0f;

// camera focus
static float g_fx = 500, g_fy = 343, g_fz = 1.0f;

// exterior
static bool  g_bridgeLowering = false, g_eyesTold = false, g_glimpse = false;
static float g_glimpseT = 8.0f, g_glimpseLife = 0.0f, g_bridgeT = 0.0f;
static float g_ringTimes[6]; static int g_ringN = 0;
static bool  g_gateTold = false;

// puzzles / fragments
static int   g_waitFrag = -1;                    // fragment waiting to be collected
static int   g_flyFrag = -1; static float g_flyT = 0.0f, g_flash = 0.0f;
static bool  g_clueTold = false, g_gearTold = false, g_mirrorTold = false, g_pendTold = false;
static int   g_wrongPortraits = 0;
static float g_mem = 0.0f, g_memTarget = 0.0f;   // dragon's memory (cinematic)
static float g_page = 0.0f, g_pageTarget = 0.0f; // the combined story page (tower)

// tower gravity
static bool  g_flipAnim = false; static float g_flipT = 0.0f, g_lev = 0.0f, g_levTarget = 0.0f;

// finale
static bool  g_symActive = false, g_sceneTfDone = false, g_surpriseStarted = false;
static float g_tfT = 0.0f;
static float g_starA = 0.0f, g_starTarget = 0.0f;
static float g_dragonBack = -1.0f;               // timer: the dragon returns as a small illustration

// hints
static std::string g_hintMsg; static float g_hintT = 0.0f;
static const char* g_label = 0;
static int   g_hoverObj = 0;

static const float HERO_STOP[3] = { 420.0f, 360.0f, 300.0f };

static void enter(Phase p) { setPhase(p); g_step = 0; }
static void startScene(int sc) { castle_story::start(sc); g_idle = 0; }

static void tryBanter(int id)
{
    if (id <= 0 || castle_story::active() || castle_story::banterActive() || g_banterCd > 0) return;
    castle_story::banter(id);
    g_banterCd = 3.0f;
}

static float lightTarget()
{
    const State& s = st();
    float done = (s.puzzleDone[0] ? 1.0f : 0.0f) + (s.puzzleDone[1] ? 1.0f : 0.0f) + (s.puzzleDone[2] ? 1.0f : 0.0f);
    switch (s.phase)
    {
    case CASTLE_UNFOLDING: case CASTLE_EXTERIOR: return 0.0f;
    case HALL_OF_IMPOSSIBLE_THINGS: case LIBRARY_OF_LOST_MEMORIES: case UPSIDE_DOWN_TOWER: return 0.05f + 0.12f * done;
    case FINAL_PAGE: case DRAGON_REVELATION: return 0.5f;
    default: return 1.0f;
    }
}

static Phase phaseForRoom(int r)
{
    switch (r)
    {
    case RM_HALL: return HALL_OF_IMPOSSIBLE_THINGS;
    case RM_LIBRARY: return LIBRARY_OF_LOST_MEMORIES;
    case RM_TOWER: return UPSIDE_DOWN_TOWER;
    default: return CASTLE_EXTERIOR;
    }
}

void startChapter3()
{
    resetState();
    g_complete = false; g_closeStarted = false; g_skipChain = false; g_step = 0; g_fast = false; g_heroesIn = false;
    g_idle = 0; g_zoomT = 0; g_banterCd = 0;
    g_wipe = -1; g_wipeTo = RM_EXTERIOR; g_wipeKind = 0; g_wipeSwitched = false;
    g_pendingIntro = 0; g_introDelay = 0;
    g_fx = 500; g_fy = 343; g_fz = 1.0f;
    g_bridgeLowering = false; g_eyesTold = false; g_glimpse = false; g_glimpseT = 8.0f; g_glimpseLife = 0; g_bridgeT = 0; g_ringN = 0; g_gateTold = false;
    g_waitFrag = -1; g_flyFrag = -1; g_flyT = 0; g_flash = 0;
    g_clueTold = g_gearTold = g_mirrorTold = g_pendTold = false; g_wrongPortraits = 0;
    g_mem = g_memTarget = 0; g_page = g_pageTarget = 0;
    g_flipAnim = false; g_flipT = 0; g_lev = g_levTarget = 0;
    g_symActive = false; g_sceneTfDone = false; g_surpriseStarted = false; g_tfT = 0; g_starA = g_starTarget = 0; g_dragonBack = -1;
    g_hintMsg.clear(); g_hintT = 0; g_label = 0; g_hoverObj = 0;
    seedRandom(3030);
    castle_env::init();
    castle_obj::init();
    castle_chara::init();
    castle_fx::init();
    castle_story::init();
    castle_ui::init();
    castle_pz::init();
    castle_rooms::init();
    castle_chara::setGround(HERO_Y);
    audio::startMusic();
}

// ------------------------------------------------------------
// camera, coordinates
// ------------------------------------------------------------
static float camZ() { return st().room == RM_EXTERIOR ? st().camZoom : g_fz; }
static float camX() { return st().room == RM_EXTERIOR ? 500.0f : g_fx; }
static float camY() { return st().room == RM_EXTERIOR ? 343.0f : g_fy; }
static void toWorld(float x, float y, float& wx, float& wy)
{
    float z = camZ();
    wx = camX() + (x - 500.0f) / z;
    wy = camY() + (y - 343.0f) / z;
}

static void cameraTarget(float& tx, float& ty, float& tz)
{
    tx = 500; ty = 343; tz = 1.0f;
    const State& s = st();
    if (castle_story::active()) return;
    if (s.room == RM_HALL && castle_pz::p1Active()) { tx = 520; ty = 380; tz = 1.14f; }
    else if (s.room == RM_TOWER && castle_pz::p3Step() == castle_pz::P3_PENDULUM) { tx = 640; ty = 400; tz = 1.12f; }
}

// ------------------------------------------------------------
// rooms
// ------------------------------------------------------------
static void standHeroes(const float* from, const float* to, bool walk)
{
    for (int i = 0; i < 3; i++)
    {
        if (walk) { place(i, from[i], to[i] >= from[i] ? 1 : -1); walkTo(i, to[i], 105.0f); }
        else place(i, to[i], 1);
    }
}

static void startWipe(int room, int kind)
{
    if (g_wipe >= 0) return;
    g_wipe = 0; g_wipeTo = room; g_wipeKind = kind; g_wipeSwitched = false;
    audio::play(audio::SFX_PAGE);
}

static void ambientFor(int room)
{
    switch (room)
    {
    case RM_HALL: castle_fx::setAmbient(100, 220, 900, 520, 5.0f, true); break;
    case RM_LIBRARY: castle_fx::setAmbient(100, 230, 900, 540, 9.0f, false); break;
    case RM_TOWER: castle_fx::setAmbient(100, 220, 900, 540, 8.0f, false); break;
    case RM_TERRACE: castle_fx::setAmbient(100, 250, 900, 500, 6.0f, false); break;
    default: castle_fx::setAmbient(80, 200, 920, 470, 3.0f, false); break;
    }
}

// called at the middle of the page turn: the room really changes here
static void switchRoom(int room, int kind)
{
    State& s = st();
    int from = s.room;
    s.room = (Room)room;
    castle_pz::p2Close();
    castle_chara::dragonDisappear();
    g_glimpse = false;
    castle_chara::setLevitate(0); castle_chara::setTilt(0);
    castle_chara::setGround(room == RM_EXTERIOR ? HERO_Y : ROOM_HERO_Y);
    ambientFor(room);
    g_fx = 500; g_fy = 343; g_fz = 1.0f;
    g_pendingIntro = 0; g_introDelay = 0;
    static const float L3[3] = { 40, 10, -20 }, L3x[3] = { 250, 205, 160 };
    static const float R3[3] = { 970, 1000, 1030 };

    if (kind == 1) { enter(FINAL_PAGE); }
    else if (kind == 2) { enter(CASTLE_TRANSFORMATION); }
    else if (s.phase >= CASTLE_EXTERIOR && s.phase <= UPSIDE_DOWN_TOWER) { enter(phaseForRoom(room)); }

    switch (room)
    {
    case RM_EXTERIOR:
        if (kind == 2) { static const float t[3] = { 400, 350, 300 }; standHeroes(0, t, false); s.camZoom = 1.0f; }
        else { standHeroes(0, HERO_STOP, false); s.camZoom = 1.0f; }
        for (int i = 0; i < 3; i++) face(i, 1);
        break;
    case RM_HALL:
    {
        if (from == RM_LIBRARY) { static const float to[3] = { 690, 645, 600 }; standHeroes(R3, to, true); for (int i = 0; i < 3; i++) face(i, -1); }
        else standHeroes(L3, L3x, true);
        if (!s.introDone[1]) { g_pendingIntro = castle_dlg::SC_HALL_ENTER; }
        else if (!castle_pz::p1Solved()) castle_pz::p1Activate(true);
        break;
    }
    case RM_LIBRARY:
    {
        if (from == RM_TOWER) { static const float to[3] = { 760, 720, 680 }; standHeroes(R3, to, true); }
        else standHeroes(L3, L3x, true);
        if (!s.introDone[2]) g_pendingIntro = castle_dlg::SC_LIB_ENTER;
        break;
    }
    case RM_TOWER:
    {
        standHeroes(L3, L3x, true);
        if (!s.introDone[3]) { castle_rooms::setGravity(180.0f); g_pendingIntro = castle_dlg::SC_TOWER_ENTER; }
        else castle_rooms::setGravity(0.0f);
        break;
    }
    case RM_TERRACE:
    {
        static const float to[3] = { 240, 195, 150 };
        standHeroes(L3, to, true);
        g_introDelay = 0;
        break;
    }
    }
    s.phaseT = 0.0f;
}

static void navigate(int room) { startWipe(room, 0); }

static void updateWipe(float dt)
{
    if (g_wipe < 0) return;
    g_wipe += dt / 1.15f;
    if (!g_wipeSwitched && g_wipe >= 0.5f) { g_wipeSwitched = true; switchRoom(g_wipeTo, g_wipeKind); }
    if (g_wipe >= 1.0f) { g_wipe = -1.0f; g_tfT = 0.0f; }
}

// ------------------------------------------------------------
// fragments
// ------------------------------------------------------------
static void collectFragment(int i)
{
    g_waitFrag = -1;
    g_flyFrag = i; g_flyT = 0.0f;
    castle_rooms::showFragment(i, false);
    float x, y; castle_rooms::fragmentPos(i, x, y);
    castle_fx::sparkleBurst(x, y, 24, true);
    audio::play(audio::SFX_FOUND);
}

static void fragmentLanded(int i)
{
    State& s = st();
    s.fragment[i] = true; s.puzzleDone[i] = true;
    g_flash = 1.0f; g_flyFrag = -1;
    audio::play(audio::SFX_SPARKLE);
    char buf[64]; std::sprintf(buf, "Story Fragment %d of 3 collected!", castle::fragmentCount());
    castle_ui::toast(buf, 3.0f);
    if (i == 1) { s.libStairOpen = true; audio::play(audio::SFX_MECH); }
    if (i == 2) { startScene(castle_dlg::SC_TOWER_SOLVED); }
    celebrate(0.6f);
}

static void updateFly(float dt)
{
    g_flash = std::max(0.0f, g_flash - dt * 1.5f);
    if (g_flyFrag < 0) return;
    g_flyT += dt / 1.1f;
    if (g_flyT >= 1.0f) fragmentLanded(g_flyFrag);
}

static void drawFlyingFragment()
{
    if (g_flyFrag < 0) return;
    float x0, y0; castle_rooms::fragmentPos(g_flyFrag, x0, y0);
    float x1, y1; castle_ui::slotPos(g_flyFrag, x1, y1);
    float t = easeInOutCubic(clamp01(g_flyT));
    float x = lerp(x0, x1, t), y = lerp(y0, y1, t) + std::sin(t * PI) * 90.0f;
    castle_obj::drawFragment(x, y, lerp(1.5f, 0.75f, t), t * 360.0f, 1.0f);
}

// ------------------------------------------------------------
// scripted events (from dialogue lines and puzzles)
// ------------------------------------------------------------
static void handleStoryEvent(int ev)
{
    using namespace castle_dlg;
    switch (ev)
    {
    case EV_TOWER_MOVE:
        castle_obj::moveTower(); castle_obj::flagFlutter(1.0f); audio::play(audio::SFX_TREE);
        setMood(C_PIP, M_SURPRISE, 1.6f); setMood(C_FLICK, M_SURPRISE, 1.2f);
        break;
    case EV_DRAGON_TOWER: dragonAppear(768, 500, -1, 0.7f, false); dragonFace(-1); break;
    case EV_DRAGON_VANISH: dragonDisappear(); break;
    case EV_CHAIR_MOVE: castle_rooms::chairFlee(posX(C_PIP)); setMood(C_PIP, M_SURPRISE, 1.4f); break;
    case EV_PORTRAIT_WAKE: castle_rooms::wakePortrait(); setMood(C_FLICK, M_SURPRISE, 1.2f); break;
    case EV_BOOK_HIT: castle_rooms::bookHitsFlick(posX(C_FLICK), posY(C_FLICK) + 90); setMood(C_FLICK, M_SURPRISE, 1.4f); setMood(C_PIP, M_LAUGH, 1.4f); break;
    case EV_DRAGON_SHELF: dragonAppear(630, 330, -1, 0.55f, false); dragonFace(-1); break;
    case EV_FLOAT_UP: g_levTarget = 1.0f; setMood(C_PIP, M_SURPRISE, 3.0f); setMood(C_TOCK, M_SURPRISE, 3.0f); audio::play(audio::SFX_WHIRR); break;
    case EV_GRAVITY_NORMAL: g_flipAnim = true; g_flipT = 0.0f; g_levTarget = 0.0f; audio::play(audio::SFX_MECH); break;
    case EV_FRAGMENTS_COMBINE: g_pageTarget = 1.0f; audio::play(audio::SFX_ALLFOUND); setMood(C_TOCK, M_THINK, 4.0f); break;
    case EV_DRAGON_LOWER: dragonLower(3.0f); break;
    case EV_SHOW_SYMBOLS: castle_pz::symShow(true); audio::play(audio::SFX_SPARKLE); break;
    case EV_LAUGH:
        for (int i = 0; i < 3; i++) setMood(i, M_LAUGH, 2.5f);
        castle_fx::confetti(500, 420, 24);
        break;
    case EV_DRAGON_SMILE: dragonSmile(4.0f); break;
    case EV_FOLD: g_step = 10; st().folded = 0.0001f; dragonDisappear(); g_dragonBack = 1.6f; audio::play(audio::SFX_PAGE); break;
    case EV_STAR_APPEAR: g_starTarget = 1.0f; audio::play(audio::SFX_SPARKLE); setMood(C_TOCK, M_THINK, 4.0f); break;
    case EV_STAR_VANISH: g_starTarget = 0.0f; break;
    case EV_BOOK_CLOSE: enter(CHAPTER_COMPLETED); dragonDisappear(); castle_end::begin(); break;
    case EV_MEMORY_BEGIN: g_memTarget = 1.0f; audio::play(audio::SFX_RESTORE); break;
    case EV_MEMORY_END: g_memTarget = 0.0f; castle_rooms::showFragment(1, true); g_waitFrag = 1; break;
    default: break;
    }
}

static void handlePuzzleEvent(int ev)
{
    State& s = st();
    switch (ev)
    {
    case castle_pz::PZ_P1_SOLVED:
        s.hallDoorOpen = true;
        castle_rooms::showFragment(0, true); g_waitFrag = 0;
        audio::play(audio::SFX_SUCCESS);
        startScene(castle_dlg::SC_HALL_SOLVED);
        break;
    case castle_pz::PZ_P2_WRONG:
        castle_ui::toast("Not quite - think about what has to happen first.", 2.6f);
        break;
    case castle_pz::PZ_P2_SOLVED:
        castle_pz::p2Close();
        startScene(castle_dlg::SC_LIB_MEMORY);
        break;
    case castle_pz::PZ_P3_GEARS: castle_ui::toast("The gears are in place! Now guide the light.", 3.0f); break;
    case castle_pz::PZ_P3_CHARGED: castle_ui::toast("The mechanism is charged! Stop the pendulum...", 3.0f); castle_fx::sparkleBurst(MECH_X, MECH_Y, 20, true); break;
    case castle_pz::PZ_P3_SOLVED:
        s.towerOpen = true;
        castle_rooms::showFragment(2, true); g_waitFrag = 2;
        audio::play(audio::SFX_SUCCESS);
        castle_fx::sparkleBurst(790, 270, 30, true);
        castle_ui::toast("A hidden door opens - and a glowing fragment appears!", 3.5f);
        break;
    case castle_pz::PZ_SYMBOLS_DONE:
        g_symActive = false;
        g_sceneTfDone = false; g_surpriseStarted = false;
        startWipe(RM_EXTERIOR, 2);
        break;
    default: break;
    }
}

// ------------------------------------------------------------
// interaction
// ------------------------------------------------------------
// the hint button belongs to the puzzle rooms only; the final stage explains itself through its dialogue
static bool hintAvailable() { return st().room != RM_TERRACE && st().phase < FINAL_PAGE; }
static bool storyBlocking() { return castle_story::active(); }

static bool interactive()
{
    const State& s = st();
    if (storyBlocking() || g_wipe >= 0 || g_flipAnim || g_flyFrag >= 0 || g_mem > 0.05f || g_pendingIntro) return false;
    switch (s.phase)
    {
    case CASTLE_EXTERIOR: return s.introDone[0];
    case HALL_OF_IMPOSSIBLE_THINGS: return s.introDone[1];
    case LIBRARY_OF_LOST_MEMORIES: return s.introDone[2];
    case UPSIDE_DOWN_TOWER: return s.introDone[3] && castle_rooms::gravity() < 0.5f;
    case DRAGON_REVELATION: return g_symActive;
    default: return false;
    }
}

static bool fragmentHere(float wx, float wy)
{
    if (g_waitFrag < 0) return false;
    int r = g_waitFrag == 0 ? RM_HALL : (g_waitFrag == 1 ? RM_LIBRARY : RM_TOWER);
    if (st().room != r) return false;
    float x, y; castle_rooms::fragmentPos(g_waitFrag, x, y);
    return std::hypot(wx - x, wy - y) < 48.0f;
}

static const char* nudge()
{
    const State& s = st();
    if (!interactive()) return 0;
    if (g_waitFrag >= 0)
    {
        int r = g_waitFrag == 0 ? RM_HALL : (g_waitFrag == 1 ? RM_LIBRARY : RM_TOWER);
        if (s.room == r) return "Click the glowing story fragment";
    }
    switch (s.room)
    {
    case RM_EXTERIOR: return s.bridgeDone ? "Click the castle gate to go inside" : "Ring the bell beside the moat";
    case RM_HALL:
        if (!castle_pz::p1Solved()) return "Which painting answers the riddle?";
        return s.hallDoorOpen ? "Take the new door on the right" : 0;
    case RM_LIBRARY:
        if (!castle_pz::p2Solved())
        {
            int n = 0; for (int i = 0; i < 3; i++) if (castle_pz::p2ClueFound(i)) n++;
            return n < 3 ? "Click the glowing floating books" : "Click the reading table";
        }
        return "Climb the spiral staircase";
    case RM_TOWER:
        switch (castle_pz::p3Step())
        {
        case castle_pz::P3_GEARS: return "Turn the gears until each notch meets its golden mark";
        case castle_pz::P3_MIRRORS: return "Turn the mirrors to guide the light into the orb";
        case castle_pz::P3_PENDULUM: return "Click the pendulum as it passes the green zone";
        case castle_pz::P3_MECH: return "Click the glowing mechanism";
        default: return s.towerOpen ? "Go through the hidden door" : 0;
        }
    case RM_TERRACE:
        return castle_pz::symCount() < 3 ? "Touch the symbols: heart, flower, key" : 0;
    }
    return 0;
}

static const char* hintForContext()
{
    const State& s = st();
    if (g_waitFrag >= 0) return "Click the glowing story fragment to collect it.";
    switch (s.room)
    {
    case RM_HALL: if (!castle_pz::p1Solved()) return castle_pz::hint(1); break;
    case RM_LIBRARY: if (!castle_pz::p2Solved()) return castle_pz::hint(2); break;
    case RM_TOWER: if (!s.puzzleDone[2]) return castle_pz::hint(3); break;
    case RM_TERRACE: if (castle_pz::symCount() < 3) return castle_pz::hint(4); break;
    default: break;
    }
    const char* n = nudge();
    return n ? n : "Look around - the castle is full of surprises.";
}

static void showHint()
{
    g_hintMsg = hintForContext();
    g_hintT = 7.0f;
    audio::play(audio::SFX_CLICK);
}

static void ringBell()
{
    State& s = st();
    castle_obj::ringBell();
    audio::play(audio::SFX_BELL);
    s.bellRings++;
    castle_fx::sparkleBurst(BELL_X, BELL_Y + 28, 6, true);
    float t = s.time;
    if (g_ringN < 6) g_ringTimes[g_ringN++] = t;
    else { for (int i = 0; i < 5; i++) g_ringTimes[i] = g_ringTimes[i + 1]; g_ringTimes[5] = t; }
    if (s.bellRings == 1) tryBanter(castle_dlg::B_BELL_FIRST);
    if (!g_bridgeLowering && !s.bridgeDone) { g_bridgeLowering = true; audio::play(audio::SFX_MECH); castle_obj::flagFlutter(0.7f); }
    int quick = 0; for (int i = 0; i < g_ringN; i++) if (t - g_ringTimes[i] < 3.5f) quick++;
    if (quick >= 4)
    {
        castle_obj::birdPop(); castle_fx::birds(608, 330, 3); audio::play(audio::SFX_FLUTTER);
        g_ringN = 0;
        tryBanter(castle_dlg::B_BIRD);
    }
}

static void clickExterior(float wx, float wy)
{
    State& s = st();
    if (castle_obj::bellHit(wx, wy)) { ringBell(); return; }
    int w = castle_obj::windowHit(wx, wy);
    if (w >= 0)
    {
        castle_obj::windowEyes(w); audio::play(audio::SFX_FLUTTER);
        if (!g_eyesTold) { g_eyesTold = true; tryBanter(castle_dlg::B_EYES); }
        return;
    }
    if (castle_obj::bridgeHit(wx, wy))
    {
        if (s.bridgeDone)
        {
            audio::play(audio::SFX_DOOR);
            for (int i = 0; i < 3; i++) walkTo(i, 500.0f + (1 - i) * 24.0f, 120.0f);
            navigate(RM_HALL);
        }
        else
        {
            castle_obj::bridgePoke(); audio::play(audio::SFX_CLICK);
            castle_ui::toast("The drawbridge is stuck. Perhaps something nearby can wake it...", 3.0f);
        }
        return;
    }
    if (castle_obj::castleHit(wx, wy)) { castle_obj::flagFlutter(0.8f); castle_fx::sparkleBurst(wx, wy, 8, false); audio::play(audio::SFX_CLICK); return; }
    castle_env::poke(wx, wy);
}

static void clickHall(int o)
{
    using namespace castle_dlg;
    State& s = st();
    switch (o)
    {
    case O_H_BIRD: case O_H_MOON: case O_H_FLOWER:
        if (castle_pz::p1Active())
        {
            int r = castle_pz::p1Choose(o - O_H_BIRD);
            if (r == 1) { castle_fx::sparkleBurst(525, 410, 30, true); setMood(C_PIP, M_HAPPY, 2.5f); setMood(C_TOCK, M_HAPPY, 2.5f); celebrate(0.4f); }
            else if (r == 0) { audio::play(audio::SFX_WRONG); tryBanter((++g_wrongPortraits % 2) ? B_WRONG_PORTRAIT : B_RIGHT_NEAR); }
        }
        else if (!castle_pz::p1Solved()) castle_ui::toast("Listen to the portrait's riddle first.", 2.2f);
        else { audio::play(audio::SFX_CLICK); castle_fx::sparkleBurst(435, 410, 8, true); }
        return;
    case O_H_RIDDLE:
        castle_rooms::poke(o);
        if (!castle_pz::p1Solved() && s.introDone[1]) startScene(SC_HALL_RIDDLE);
        return;
    case O_H_DOOR_BACK: audio::play(audio::SFX_DOOR); navigate(RM_EXTERIOR); return;
    case O_H_DOOR_FWD:
        if (s.hallDoorOpen) { audio::play(audio::SFX_DOOR); navigate(RM_LIBRARY); }
        else { audio::play(audio::SFX_WRONG); tryBanter(B_LOCKED_DOOR); castle_ui::toast("Locked. Something in this hall must open it.", 2.5f); }
        return;
    default: tryBanter(castle_rooms::poke(o)); return;
    }
}

static void clickLibrary(int o)
{
    using namespace castle_dlg;
    State& s = st();
    switch (o)
    {
    case O_L_CLUE0: case O_L_CLUE1: case O_L_CLUE2:
    {
        int i = o - O_L_CLUE0;
        bool first = !castle_pz::p2ClueFound(i);
        castle_pz::p2Clue(i); castle_rooms::clueOpen(i);
        audio::play(audio::SFX_PAGE);
        castle_ui::toast(castle_pz::p2ClueText(i), 5.0f);
        if (first && !g_clueTold) { g_clueTold = true; tryBanter(B_CLUE_FOUND); }
        return;
    }
    case O_L_TABLE:
    {
        if (castle_pz::p2Solved()) { castle_ui::toast("The forgotten story is whole again.", 2.5f); return; }
        int n = 0; for (int i = 0; i < 3; i++) if (castle_pz::p2ClueFound(i)) n++;
        if (n < 3) { castle_ui::toast("Three pages lie scattered here... the floating books know their order.", 3.2f); audio::play(audio::SFX_CLICK); }
        else { castle_pz::p2Open(); audio::play(audio::SFX_PAGE); }
        return;
    }
    case O_L_STAIRS:
        if (s.libStairOpen) { audio::play(audio::SFX_DOOR); navigate(RM_TOWER); }
        else { audio::play(audio::SFX_WRONG); castle_ui::toast("The staircase will not move... the forgotten story is still in pieces.", 3.0f); }
        return;
    case O_L_DOOR_BACK: audio::play(audio::SFX_DOOR); navigate(RM_HALL); return;
    default: tryBanter(castle_rooms::poke(o)); return;
    }
}

static void clickTower(int o)
{
    using namespace castle_dlg;
    State& s = st();
    switch (o)
    {
    case O_T_GEAR0: case O_T_GEAR1: case O_T_GEAR2:
    {
        int r = castle_pz::p3Gear(o - O_T_GEAR0);
        if (r < 0) { audio::play(audio::SFX_WRONG); tryBanter(B_GEAR_JAM); }
        else if (r == 1) { audio::play(audio::SFX_MECH); if (!g_gearTold) { g_gearTold = true; tryBanter(B_GEAR); } }
        return;
    }
    case O_T_MIRROR0: case O_T_MIRROR1:
    {
        int r = castle_pz::p3Mirror(o - O_T_MIRROR0);
        if (r == 1) { audio::play(audio::SFX_CLICK); if (!g_mirrorTold) { g_mirrorTold = true; tryBanter(B_MIRROR_TOWER); } }
        else { audio::play(audio::SFX_WRONG); castle_ui::toast("The mirrors are stiff - set the gears first.", 2.5f); }
        return;
    }
    case O_T_PENDULUM:
    {
        int r = castle_pz::p3Pendulum();
        if (r == 2) { if (!g_pendTold) { g_pendTold = true; tryBanter(B_PENDULUM); } }
        else if (r == 1) { castle_fx::sparkleBurst(790, 380, 24, true); audio::play(audio::SFX_SUCCESS); }
        else if (r == 0) { castle_ui::toast("Too early! Wait for the pendulum to cross the green mark.", 2.6f); audio::play(audio::SFX_WRONG); }
        else castle_ui::toast("Careful - the pendulum is part of the mechanism.", 2.2f);
        return;
    }
    case O_T_MECH:
        if (castle_pz::p3Mech() == 1) { castle_fx::sparkleBurst(MECH_X, MECH_Y, 30, true); audio::play(audio::SFX_RESTORE); }
        else { audio::play(audio::SFX_WRONG); castle_ui::toast("The mechanism is not ready yet. Finish the other steps first.", 2.8f); }
        return;
    case O_T_DOOR_BACK: audio::play(audio::SFX_DOOR); navigate(RM_LIBRARY); return;
    case O_T_DOOR_FWD:
        if (s.towerOpen && castle::fragmentCount() == 3 && !storyBlocking()) { audio::play(audio::SFX_DOOR); startWipe(RM_TERRACE, 1); }
        else castle_ui::toast("Collect the glowing fragment first.", 2.2f);
        return;
    default: tryBanter(castle_rooms::poke(o)); return;
    }
}

static void clickTerrace(int o)
{
    if (o >= castle::O_F_SYM0 && o <= castle::O_F_SYM2)
    {
        int i = o - castle::O_F_SYM0;
        int r = castle_pz::symClick(i);
        float x, y; castle_rooms::symbolPos(i, x, y);
        if (r == 1)
        {
            castle_fx::sparkleBurst(x, y, 30, true); castle_fx::swirl(x, y, 20, true);
            setMood(i, M_HAPPY, 2.5f); celebrate(0.3f);
            st().symbol[i] = true;
        }
        else if (r == 0) castle_ui::toast("Not that one yet - follow the story: Courage, Friendship, then Wisdom.", 3.0f);
    }
}

static void clickWorld(float x, float y)
{
    State& s = st();
    g_idle = 0;
    float wx, wy; toWorld(x, y, wx, wy);

    if (fragmentHere(wx, wy)) { collectFragment(g_waitFrag); return; }

    if (castle_chara::dragonVisible() && castle_chara::dragonHit(wx, wy))
    {
        castle_fx::sparkleBurst(wx, wy, 14, false);
        if (g_glimpse) { dragonDisappear(); g_glimpse = false; castle_ui::toast("It vanished again! What are you hiding?", 2.5f); }
        return;
    }
    int o = O_NONE;
    if (s.room != RM_EXTERIOR) o = castle_rooms::hit(s.room, wx, wy);
    switch (s.room)
    {
    case RM_EXTERIOR: { int h = heroHit(wx, wy); if (h >= 0) { heroPoke(h); return; } clickExterior(wx, wy); return; }
    case RM_HALL: if (o) { clickHall(o); return; } break;
    case RM_LIBRARY: if (o) { clickLibrary(o); return; } break;
    case RM_TOWER: if (o) { clickTower(o); return; } break;
    case RM_TERRACE: if (o) { clickTerrace(o); return; } break;
    }
    int h = heroHit(wx, wy);
    if (h >= 0) { heroPoke(h); return; }
    castle_fx::sparkleBurst(wx, wy, 4, false);
}

// ------------------------------------------------------------
// hover
// ------------------------------------------------------------
static void updateHover()
{
    float mx = mouseX(), my = mouseY();
    g_label = 0; g_hoverObj = 0;
    bool hand = false;
    bool hb = hintAvailable() && castle_ui::hintButtonHit(mx, my);
    if (castle_ui::backButtonHit(mx, my) || hb) { castle_ui::setHover(true); if (hb) g_label = "Need a hint?"; return; }
    if (st().phase == CHAPTER_COMPLETED)
    {
        const char* l = castle_end::hover(mx, my, st().endCard);
        castle_ui::setHover(l != 0);
        g_label = (l && l[0]) ? l : 0;
        return;
    }
    if (pl::paused() || castle_story::panelHit(mx, my)) { castle_ui::setHover(castle_story::panelHit(mx, my)); return; }
    if (castle_pz::p2IsOpen()) { castle_ui::setHover(true); return; }
    if (!interactive()) { castle_ui::setHover(false); return; }
    State& s = st();
    float wx, wy; toWorld(mx, my, wx, wy);
    if (fragmentHere(wx, wy)) g_label = "Story Fragment - click to collect";
    else if (castle_chara::dragonVisible() && castle_chara::dragonHit(wx, wy)) g_label = castle_chara::name(C_DRAGON);
    else if (s.room == RM_EXTERIOR)
    {
        if (castle_obj::bellHit(wx, wy)) g_label = "Castle bell - click to ring";
        else if (castle_obj::windowHit(wx, wy) >= 0) g_label = "Tower window";
        else if (heroHit(wx, wy) >= 0) g_label = castle_chara::name(heroHit(wx, wy));
        else if (castle_obj::bridgeHit(wx, wy)) g_label = s.bridgeDone ? "Castle gate - click to enter" : "Drawbridge";
        else if (castle_obj::castleHit(wx, wy)) g_label = "The castle that moves";
        else g_label = castle_env::hover(wx, wy);
    }
    else
    {
        int o = castle_rooms::hit(s.room, wx, wy);
        g_hoverObj = o;
        g_label = castle_rooms::label(o);
        if (!g_label && heroHit(wx, wy) >= 0) g_label = castle_chara::name(heroHit(wx, wy));
    }
    hand = g_label != 0;
    castle_ui::setHover(hand);
}

// ------------------------------------------------------------
// update
// ------------------------------------------------------------
static void updateIntro(float dt)
{
    if (!g_pendingIntro || g_wipe >= 0 || storyBlocking()) return;
    if (!allArrived()) return;
    g_introDelay += dt;
    if (g_introDelay < 0.6f) return;
    int sc = g_pendingIntro; g_pendingIntro = 0; g_introDelay = 0;
    for (int i = 0; i < 3; i++) face(i, 1);
    startScene(sc);
}

static void updateGravity(float dt)
{
    g_lev += (g_levTarget - g_lev) * clamp01(dt * 2.5f);
    castle_chara::setLevitate(g_lev);
    castle_chara::setTilt(g_lev > 0.05f ? std::sin(st().time * 2.0f) * 22.0f * g_lev : 0.0f);
    if (g_flipAnim)
    {
        g_flipT += dt / 2.8f;
        float k = easeInOutCubic(clamp01(g_flipT));
        castle_rooms::setGravity(180.0f * (1.0f - k));
        if (g_flipT >= 1.0f)
        {
            g_flipAnim = false; castle_rooms::setGravity(0.0f);
            g_levTarget = 0; g_lev = 0; castle_chara::setLevitate(0); castle_chara::setTilt(0);
            audio::play(audio::SFX_BOING);
            for (int i = 0; i < 3; i++) setMood(i, M_IDLE, 0.1f);
        }
    }
}

static void handleSceneDone(int done)
{
    using namespace castle_dlg;
    State& s = st();
    switch (done)
    {
    case SC_EXT_ARRIVAL: s.introDone[0] = true; lookAt(500, 340); break;
    case SC_HALL_ENTER: startScene(SC_HALL_RIDDLE); break;
    case SC_HALL_RIDDLE: s.introDone[1] = true; castle_pz::p1Activate(true); setMood(C_TOCK, M_THINK, 2.5f); break;
    case SC_HALL_SOLVED: break;
    case SC_LIB_ENTER: s.introDone[2] = true; break;
    case SC_LIB_MEMORY: g_memTarget = 0.0f; break;
    case SC_TOWER_ENTER: s.introDone[3] = true; break;
    case SC_TOWER_SOLVED: g_pageTarget = 0.0f; castle_ui::toast("Go through the hidden door on the right.", 3.5f); break;
    case SC_CONFRONT: enter(DRAGON_REVELATION); startScene(SC_REVEAL); break;
    case SC_REVEAL: startScene(SC_SYMBOLS_INTRO); break;
    case SC_SYMBOLS_INTRO: g_symActive = true; g_idle = 0; break;
    case SC_SYMBOLS_DONE: g_sceneTfDone = true; break;
    default: break;
    }
}

void updateChapter3()
{
    State& s = st();
    float dt = pl::dt();
    s.time += dt; s.phaseT += dt;
    g_idle += dt;
    g_banterCd = std::max(0.0f, g_banterCd - dt);
    if (g_hintT > 0) g_hintT -= dt;

    castle_env::update(dt);
    castle_obj::update(dt);
    castle_chara::update(dt);
    castle_fx::update(dt);
    castle_pz::update(dt);
    castle_rooms::update(dt);
    castle_story::update(dt);
    castle_ui::update(dt);

    updateWipe(dt);
    updateFly(dt);
    updateGravity(dt);
    updateIntro(dt);

    g_mem += (g_memTarget - g_mem) * clamp01(dt * 2.0f);
    g_page += (g_pageTarget - g_page) * clamp01(dt * 2.0f);
    g_starA += (g_starTarget - g_starA) * clamp01(dt * 2.5f);

    // camera focus
    {
        float tx, ty, tz; cameraTarget(tx, ty, tz);
        float k = clamp01(dt * 2.5f);
        g_fx += (tx - g_fx) * k; g_fy += (ty - g_fy) * k; g_fz += (tz - g_fz) * k;
    }
    s.light += (lightTarget() - s.light) * clamp01(dt * 0.9f);

    // bridge
    if (g_bridgeLowering && !s.bridgeDone)
    {
        s.bridge = clamp01(s.bridge + dt / 2.8f);
        if (s.room == RM_EXTERIOR && rnd() < dt * 18) castle_fx::particles().mist(CX + rnd(-40, 40), 238, 1);
        if (s.bridge >= 1.0f)
        {
            s.bridge = 1.0f; s.bridgeDone = true; g_bridgeLowering = false;
            audio::play(audio::SFX_DOOR);
            if (s.room == RM_EXTERIOR) { castle_fx::sparkleBurst(CX, 190, 22, true); castle_obj::flagFlutter(1.0f); }
            if (!g_gateTold) { g_gateTold = true; castle_ui::toast("The drawbridge is down - the gate is open!", 3.0f); }
        }
    }

    // events
    for (int guard = 0; guard < 8; guard++)
    {
        while (int e = castle_pz::takeEvent()) handlePuzzleEvent(e);
        while (int e = castle_story::takeEvent()) handleStoryEvent(e);
        int done = castle_story::takeFinished();
        if (done) handleSceneDone(done);
        // SKIP STORY also skips scenes that follow straight on, so the player can start playing at once
        if (g_skipChain && castle_story::active()) castle_story::skip(); else break;
    }
    g_skipChain = false;

    switch (s.phase)
    {
    case CASTLE_UNFOLDING:
    {
        s.unfold = clamp01(s.unfold + dt / (g_fast ? 3.0f : 11.0f));
        if (!g_heroesIn && s.unfold >= 0.86f)
        {
            g_heroesIn = true;
            walkTo(C_FLICK, HERO_STOP[0], 95); walkTo(C_PIP, HERO_STOP[1], 90); walkTo(C_TOCK, HERO_STOP[2], 85);
            audio::play(audio::SFX_PAGE);
        }
        if (s.unfold >= 1.0f) { s.unfold = 1.0f; g_zoomT = 0; enter(CASTLE_EXTERIOR); }
        s.camZoom = lerp(0.80f, 0.86f, s.unfold);
        break;
    }
    case CASTLE_EXTERIOR:
    {
        if (!s.introDone[0])
        {
            g_zoomT += dt;
            float z = smooth(clamp01(g_zoomT / 3.5f));
            s.camZoom = lerp(0.86f, 1.0f, z);
            if (g_step == 0 && allArrived() && z > 0.95f && !storyBlocking())
            {
                g_step = 1;
                for (int i = 0; i < 3; i++) face(i, 1);
                lookAt(500, 340);
                startScene(castle_dlg::SC_EXT_ARRIVAL);
            }
        }
        else if (s.room == RM_EXTERIOR && g_wipe < 0)
        {
            // the dragon glimpsed now and then, never when somebody is talking
            if (g_glimpse)
            {
                g_glimpseLife -= dt;
                if (g_glimpseLife <= 0) { g_glimpse = false; dragonDisappear(); }
            }
            else if (!storyBlocking() && !castle_story::banterActive() && !castle_pz::p2IsOpen())
            {
                g_glimpseT -= dt;
                if (g_glimpseT <= 0 && !castle_chara::dragonVisible())
                {
                    g_glimpseT = rnd(18.0f, 26.0f);
                    g_glimpse = true; g_glimpseLife = 2.6f;
                    float xs[3] = { 232, 768, 500 }, ys[3] = { 470, 500, 520 };
                    int k = rndi(3);
                    dragonAppear(xs[k], ys[k], k == 0 ? 1 : -1, 0.6f, false);
                }
            }
        }
        break;
    }
    case FINAL_PAGE:
        if (g_wipe < 0 && s.room == RM_TERRACE)
        {
            if (g_step == 0 && allArrived())
            {
                g_step = 1;
                dragonAppear(760, 350, -1, 0.95f, false); dragonFace(-1);
                for (int i = 0; i < 3; i++) face(i, 1);
                castle_fx::swirl(760, 350, 40, false);
            }
            if (g_step == 1 && s.phaseT > 4.5f && !storyBlocking()) { g_step = 2; startScene(castle_dlg::SC_CONFRONT); }
        }
        break;
    case DRAGON_REVELATION:
        break;
    case CASTLE_TRANSFORMATION:
    {
        if (g_wipe >= 0 || s.room != RM_EXTERIOR) break;
        g_tfT += dt;
        if (g_tfT > 0.4f && g_step == 0) { g_step = 1; audio::play(audio::SFX_RESTORE); castle_obj::flagFlutter(1.0f); }
        if (g_step >= 1 && g_step < 10)
        {
            s.transform = clamp01(s.transform + dt / 10.0f);
            s.awaken = std::max(s.awaken, s.transform);
            if (s.transform > 0.1f && rnd() < dt * 3) castle_fx::sparkleBurst(rnd(250, 750), rnd(300, 480), 8, rnd() < 0.5f);
            if (s.transform > 0.55f && g_step == 1)
            {
                g_step = 2;
                dragonAppear(CX, 505, 1, 1.05f, false);
                dragonSpread(true);
                castle_fx::confetti(500, 420, 40);
                audio::play(audio::SFX_CELEBRATE);
            }
            if (s.transform > 0.3f && g_step <= 2 && !g_sceneTfDone && !castle_story::active() && g_tfT > 5.0f && g_step != 5)
            { if (g_step == 2) { g_step = 3; startScene(castle_dlg::SC_SYMBOLS_DONE); } }
            if (g_sceneTfDone && s.transform >= 0.999f && !g_surpriseStarted)
            {
                g_surpriseStarted = true; s.transform = 1.0f; g_step = 4;
                startScene(castle_dlg::SC_SURPRISE);
            }
        }
        if (g_step == 10)                                     // the castle folds into a pop-up illustration
        {
            s.folded = clamp01(s.folded + dt / 4.0f);
            s.camZoom = lerp(1.0f, 0.64f, easeInOutCubic(s.folded));
            if (g_dragonBack > 0)
            {
                g_dragonBack -= dt;
                if (g_dragonBack <= 0) { dragonAppear(CX, 330, 1, 0.45f, false); castle_fx::swirl(CX, 330, 24, true); }
            }
        }
        break;
    }
    case CHAPTER_COMPLETED:
    {
        float t = s.phaseT;
        celebrate(clamp01(1.0f - t / 4.0f));
        s.fade = stage(t, 0.6f, 3.2f);
        s.endCard = stage(t, 3.0f, 4.2f);
        if (t > 4.6f) { s.complete = true; g_complete = true; }
        castle_end::update(dt, s.endCard);
        break;
    }
    case PAPERLAND_CLOSING:
        s.fade = 1.0f; s.endCard = 1.0f;
        castle_end::update(dt, 1.0f);
        break;
    default: break;
    }

    updateHover();
}

// ------------------------------------------------------------
// draw
// ------------------------------------------------------------
static void drawHeroesAndFx()
{
    castle_chara::drawHeroes();
    castle_chara::drawDragon();
    castle_fx::drawRipples();
    castle_fx::drawParticles();
    castle_fx::drawBirds();
}

static void drawExterior()
{
    State& s = st();
    castle_env::drawSky();
    castle_fx::drawStars(stage(s.unfold, 0.0f, 0.12f));
    castle_env::drawMoonAndClouds();
    castle_env::drawMountains();
    castle_env::drawForest();
    castle_env::drawGround();
    castle_obj::drawCastle();
    castle_obj::drawBridge();
    castle_obj::drawBird();
    castle_obj::drawBell();
    castle_env::drawRocks();
    castle_env::drawForeground();
}

static void drawTerraceRoom()
{
    State& s = st();
    castle_env::drawSky();
    castle_fx::drawStars(1.0f);
    castle_env::drawMoonAndClouds();
    castle_env::drawTerrace();
    for (int i = 0; i < 3; i++)
    {
        float vis = castle_pz::symVisible();
        if (vis < 0.02f) break;
        float x, y; castle_rooms::symbolPos(i, x, y);
        float pop = easeOutBack(clamp01(vis));
        bool lit = castle_pz::symLit(i);
        float sh = castle_pz::symWrong(i);
        glPushMatrix(); glTranslatef(std::sin(now() * 50) * 5 * sh, 0, 0);
        castle_obj::drawSymbol(i, x, y + std::sin(now() * 2 + i) * 3, 36 * pop, lit ? 1.0f : 0.35f + 0.15f * std::sin(now() * 3 + i), lit);
        glPopMatrix();
        static const char* nm[3] = { "Courage", "Friendship", "Wisdom" };
        static const char* who[3] = { "Flick", "Pip", "Tock" };
        if (vis > 0.9f)
        {
            textCentered(x, y - 58, nm[i], GLUT_BITMAP_HELVETICA_18, Col(1.0f, 0.93f, 0.7f));
            textCentered(x, y - 76, who[i], GLUT_BITMAP_HELVETICA_12, Col(0.85f, 0.8f, 0.95f));
        }
    }
    float px, py; castle_rooms::pagePos(px, py);
    castle_obj::drawStoryPage(px, py + 30, 0.95f, castle_pz::symCount() / 3.0f, 0.5f + 0.4f * castle_pz::symCount() / 3.0f, castle_pz::symCount() < 3);
    (void)s;
}

static void drawInset(int which, float x1, float y1, float x2, float y2, float a)
{
    if (a < 0.02f) return;
    float cx = (x1 + x2) / 2, cy = (y1 + y2) / 2;
    float k = easeOutBack(clamp01(a));
    glPushMatrix(); glTranslatef(cx, cy, 0); glScalef(k, k, 1); glTranslatef(-cx, -cy, 0);
    paperShadow(3, -3, 0.3f);
    roundRect(x1 - 6, y1 - 6, x2 + 6, y2 + 6, 5, Col(0.86f, 0.66f, 0.28f));
    noShadow();
    scissor(x1, y1, x2, y2);
    float sc = (x2 - x1) / 876.0f;
    glPushMatrix(); glTranslatef(x1, y1, 0); glScalef(sc, sc, 1); glTranslatef(-L, -B, 0);
    if (which == 0) castle_rooms::drawHall(true); else castle_rooms::drawLibrary(true);
    glPopMatrix();
    scissor(L, B, R, T);
    glPopMatrix();
}

static void drawFoldCard()
{
    State& s = st();
    float f = easeInOutCubic(clamp01(s.folded));
    if (f <= 0.001f) return;
    float hw = lerp(440.0f, 292.0f, f), hh = lerp(244.0f, 172.0f, f);
    Col page(0.96f, 0.92f, 0.80f);
    float cx = 500, cy = 343;
    rect(L, B, cx - hw, T, page); rect(cx + hw, B, R, T, page);
    rect(cx - hw, B, cx + hw, cy - hh, page); rect(cx - hw, cy + hh, cx + hw, T, page);
    // card border and a crease where the castle folded flat
    glColor4f(0.60f, 0.40f, 0.20f, f);
    glLineWidth(4.0f);
    glBegin(GL_LINE_LOOP); glVertex2f(cx - hw, cy - hh); glVertex2f(cx + hw, cy - hh); glVertex2f(cx + hw, cy + hh); glVertex2f(cx - hw, cy + hh); glEnd();
    glLineWidth(1.0f);
    line(cx, cy - hh, cx, cy + hh, 1.5f, Col(0.5f, 0.35f, 0.2f, 0.25f * f));
    textCentered(cx, cy - hh - 22, "The Magical Castle", GLUT_BITMAP_TIMES_ROMAN_24, Col(0.45f, 0.25f, 0.12f, f));
}

static void drawWipe()
{
    if (g_wipe < 0) return;
    float t = g_wipe;
    Col page(0.96f, 0.92f, 0.80f), edge(0.82f, 0.70f, 0.48f);
    float W = R - L;
    if (t < 0.5f)
    {
        float e = easeInOutCubic(t / 0.5f);
        float x = L + W * e;
        rect(L, B, x, T, page);
        rectGradH(x, B, x + 26, T, withA(Col(0.2f, 0.12f, 0.05f), 0.35f), withA(Col(0.2f, 0.12f, 0.05f), 0.0f));
        line(x, B, x, T, 3, edge);
    }
    else
    {
        float e = easeInOutCubic((t - 0.5f) / 0.5f);
        float x = L + W * e;
        rect(x, B, R, T, page);
        rectGradH(x - 26, B, x, T, withA(Col(0.2f, 0.12f, 0.05f), 0.0f), withA(Col(0.2f, 0.12f, 0.05f), 0.35f));
        line(x, B, x, T, 3, edge);
    }
    for (int i = 0; i < 6; i++) { float yy = B + 60 + i * 70; textCentered(500, yy, "~ ~ ~ ~ ~ ~", GLUT_BITMAP_HELVETICA_12, Col(0.7f, 0.6f, 0.45f, 0.35f)); }
}

void drawChapter3()
{
    State& s = st();

    scissor(L, B, R, T);
    glPushMatrix();
    glTranslatef(500, 343, 0);
    glScalef(camZ(), camZ(), 1);
    glTranslatef(-camX(), -camY(), 0);

    switch (s.room)
    {
    case RM_EXTERIOR: drawExterior(); drawHeroesAndFx(); break;
    case RM_HALL: castle_rooms::drawHall(false); castle_rooms::drawFragments(RM_HALL); drawHeroesAndFx(); break;
    case RM_LIBRARY: castle_rooms::drawLibrary(false); castle_rooms::drawFragments(RM_LIBRARY); drawHeroesAndFx(); break;
    case RM_TOWER:
        castle_rooms::beginFlip();
        castle_rooms::drawTower(); castle_rooms::drawFragments(RM_TOWER);
        drawHeroesAndFx();
        castle_rooms::endFlip();
        break;
    case RM_TERRACE: drawTerraceRoom(); drawHeroesAndFx(); break;
    }
    castle_fx::drawLightOverlay();

    // glow on whatever is under the mouse
    if (g_hoverObj && interactive() && s.room != RM_EXTERIOR)
    {
        float wx, wy; toWorld(mouseX(), mouseY(), wx, wy);
        glow(wx, wy, 46, Col(1.0f, 0.92f, 0.55f, 0.12f + 0.06f * std::sin(now() * 6.0f)));
    }
    glPopMatrix();

    // the combined page in the tower
    if (g_page > 0.02f)
    {
        overlay(Col(0.05f, 0.03f, 0.10f, 0.45f * g_page));
        float k = easeOutBack(clamp01(g_page));
        castle_obj::drawStoryPage(500, 372, 1.6f * k, 1.0f, 0.9f, true);
        textCentered(500, 150, "The ending is blank...", GLUT_BITMAP_HELVETICA_18, Col(1.0f, 0.95f, 0.8f, g_page));
    }

    if (s.phase >= CASTLE_TRANSFORMATION && s.room == RM_EXTERIOR && g_wipe < 0)
    {
        float a = stage(s.transform, 0.35f, 0.5f) * (1.0f - stage(s.folded, 0.0f, 0.3f));
        drawInset(0, 74, 468, 249, 568, a);
        drawInset(1, 751, 468, 926, 568, a);
        drawFoldCard();
        if (g_starA > 0.02f)
        {
            float x = 640, y = 440 + std::sin(now() * 2) * 4;
            glow(x, y, 60 * g_starA, Col(1.0f, 0.95f, 0.6f, 0.5f * g_starA));
            star(x, y, 16 * g_starA, 6 * g_starA, 5, now() * 30, Col(1.0f, 0.93f, 0.45f, g_starA));
            sparkle4(x, y, 26 * g_starA, now() * 20, Col(1, 1, 1, 0.8f * g_starA));
        }
        if (g_step == 10 && castle_chara::dragonVisible())
            glow(CX, 330, 60, Col(1.0f, 0.88f, 0.45f, 0.35f));
    }

    castle_rooms::drawMemory(g_mem);
    drawWipe();
    scissorOff();

    castle_env::drawStageFrame();
    if (castle_pz::p2IsOpen()) castle_pz::p2Draw();
    if (s.room == RM_TOWER && s.phase == UPSIDE_DOWN_TOWER && s.introDone[3] && !s.puzzleDone[2]) castle_pz::drawStepsHud();

    const char* pill = 0;
    if (g_hintT > 0 && !g_hintMsg.empty()) pill = g_hintMsg.c_str();
    else if (g_idle > 12.0f && !castle_story::active()) pill = nudge();
    castle_ui::drawHUD(g_label, castle_pz::p2IsOpen() ? 0 : pill, pl::paused());

    if (s.phase >= UPSIDE_DOWN_TOWER || s.phase == HALL_OF_IMPOSSIBLE_THINGS || s.phase == LIBRARY_OF_LOST_MEMORIES || s.phase == CASTLE_EXTERIOR)
    {
        if (s.phase < CASTLE_TRANSFORMATION && s.phase != DRAGON_REVELATION)
        {
            castle_ui::drawRoomTitle(s.room == RM_EXTERIOR ? "Castle Exterior" : s.room == RM_HALL ? "Hall of Impossible Things" :
                                     s.room == RM_LIBRARY ? "Library of Lost Memories" : s.room == RM_TOWER ? "Upside-Down Tower" : "The Final Page");
        }
        castle_ui::drawFragmentCounter(s.fragment, g_flash);
        if (hintAvailable()) castle_ui::drawHintButton(g_idle > 25.0f);
    }
    drawFlyingFragment();
    castle_story::draw();
    if (s.phase == CHAPTER_COMPLETED || s.phase == PAPERLAND_CLOSING) { castle_ui::drawEnding(s.fade, 0.0f); castle_end::draw(s.endCard); }
    castle_ui::drawBackButton();
}

// ------------------------------------------------------------
// input
// ------------------------------------------------------------
bool handleChapter3Mouse(float x, float y)
{
    State& s = st();
    if (s.phase == PAPERLAND_CLOSING) return true;
    if (pl::paused()) return true;
    if (s.phase == CHAPTER_COMPLETED)
    {
        if (castle_end::click(x, y, s.endCard) == castle_end::CK_CLOSE && !g_closeStarted)
        { g_closeStarted = true; enter(PAPERLAND_CLOSING); startBookClose(); }
        return true;
    }
    if (castle_story::skipHit(x, y)) { castle_story::skip(); g_skipChain = true; return true; }
    if (castle_story::panelHit(x, y)) return castle_story::click(x, y);
    if (castle_story::active()) return true;
    if (s.phase == CASTLE_UNFOLDING) { g_fast = true; return true; }
    if (hintAvailable() && castle_ui::hintButtonHit(x, y) && s.phase != CASTLE_UNFOLDING) { if (g_wipe < 0) showHint(); return true; }
    if (castle_pz::p2IsOpen()) { castle_pz::p2Click(x, y); return true; }
    if (!interactive()) return true;
    clickWorld(x, y);
    return true;
}

void handleChapter3MouseMove(float x, float y) { pl::setMouse(x, y); }

void handleChapter3Keyboard(unsigned char key)
{
    State& s = st();
    if (key == 'p' || key == 'P') { pl::setPaused(!pl::paused()); return; }
    if (key == 'm' || key == 'M') { audio::toggleMute(); return; }
    if (pl::paused() || g_closeStarted) return;
    if ((key == 's' || key == 'S') && !castle_pz::p2IsOpen())
    {
        if (castle_story::active()) { castle_story::skip(); g_skipChain = true; }
        else if (castle_story::banterActive()) castle_story::advance();
        else if (s.phase == CASTLE_UNFOLDING) g_fast = true;
        return;
    }
    if (key == ' ' || key == 13)
    {
        if (s.phase == CHAPTER_COMPLETED) { if (s.endCard > 0.6f) castle_end::cheerAll(); return; }
        if (castle_story::active() || castle_story::banterActive()) castle_story::advance();
        else if (s.phase == CASTLE_UNFOLDING) g_fast = true;
        return;
    }
    if ((key == 'h' || key == 'H') && interactive() && hintAvailable()) { showHint(); return; }
    if (key == 'r' || key == 'R') startChapter3();           // reset the chapter's progress
}

void handleChapter3SpecialKey(int) {}

bool isChapter3Complete() { return g_complete; }
bool chapter3BackButtonHit(float x, float y) { return castle_ui::backButtonHit(x, y); }
bool chapter3Escape()
{
    if (pl::paused()) { pl::setPaused(false); return true; }
    if (castle_pz::p2IsOpen()) { castle_pz::p2Close(); return true; }
    return false;
}

const Chapter& chapter3()
{
    static const Chapter c = {
        "Chapter 3: The Magical Castle",
        startChapter3,
        updateChapter3,
        drawChapter3,
        handleChapter3Mouse,
        handleChapter3MouseMove,
        handleChapter3Keyboard,
        handleChapter3SpecialKey,
        chapter3BackButtonHit,
        isChapter3Complete,
        chapter3Escape
    };
    return c;
}
