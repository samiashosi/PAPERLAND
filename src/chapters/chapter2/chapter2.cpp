// ============================================================
// chapter2.cpp - the director of Chapter 2.
// Owns the phase machine (Arrival -> Clock introduction -> Exploration
// -> Puzzle -> Clock repair -> Restoration -> Complete) and wires the
// village modules together.  Everything is time based (pl::dt()).
// ============================================================
#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>

#include "chapters/chapter2/chapter2.h"
#include "chapters/chapter2/village_layout.h"
#include "chapters/chapter2/village_state.h"
#include "chapters/chapter2/village_environment.h"
#include "chapters/chapter2/village_objects.h"
#include "chapters/chapter2/village_characters.h"
#include "chapters/chapter2/village_effects.h"
#include "chapters/chapter2/village_puzzles.h"
#include "chapters/chapter2/village_story.h"
#include "chapters/chapter2/village_interactions.h"
#include "core/game.h"
#include "shared/audio.h"
#include "shared/book_animation.h"
#include "shared/paper.h"

using namespace pl;
using namespace village;

static bool  g_complete = false;
static float g_completeT = 0.0f;
static float g_afterGear = -1.0f;      // countdown after a gear flies to the HUD
static int   g_lastGear = -1;
static float g_idle = 0.0f;            // seconds without a useful click (drives the hint sparkle)
static float g_hintT = 0.0f;
static float g_doneT = -1.0f;          // countdown from the last line to the completion panel
static float g_tickT = 0.0f;
static float g_confT = 0.0f;
static bool  g_sfxBell = false, g_sfxWhirr = false, g_sfxRestore = false, g_sfxCheer = false, g_sceneEndStarted = false;
static int   g_hoverTarget = village_obj::T_NONE;
static int   g_hoverChar = -1;
static const char* g_hoverLabel = 0;
static float g_walkT = 0.0f;

// storybook flow: a page turn hides the scene change; the action runs at the middle of the turn
enum Pend { P_NONE, P_SCENE2, P_SCENE3, P_OPEN_WIND, P_OPEN_MARKET, P_OPEN_FOUNT, P_REPAIR, P_COMPLETE };
static int  g_pend = P_NONE;
static bool g_intro[3] = { false, false, false };       // page intro (narration) already read for each gear page

static const char* GEAR_NAME[3] = { "Golden Gear", "Silver Gear", "Crystal Gear" };

static bool interactive()
{
    const State& s = st();
    return !village_pz::isOpen() && !village_story::active() && !village_ui::pageTurning() && g_pend == P_NONE &&
           s.phase != C2_RESTORATION && s.phase != C2_COMPLETE &&
           s.phase != C2_ARRIVAL && s.phase != C2_CLOCK_INTRODUCTION;
}

void startChapter2()
{
    resetState();
    g_complete = false; g_completeT = 0; g_afterGear = -1; g_lastGear = -1; g_idle = 0; g_hintT = 0; g_doneT = -1;
    g_tickT = 0; g_confT = 0; g_walkT = 0;
    g_sfxBell = g_sfxWhirr = g_sfxRestore = g_sfxCheer = g_sceneEndStarted = false;
    g_hoverTarget = village_obj::T_NONE; g_hoverChar = -1;
    g_pend = P_NONE; g_intro[0] = g_intro[1] = g_intro[2] = false;
    seedRandom(2026);
    village_env::init();
    village_obj::init();
    village_chara::init();
    village_fx::init();
    village_pz::init();
    village_story::init();
    village_ui::init();
    audio::startMusic();
}

static void targetCentre(int t, float& x, float& y)
{
    switch (t)
    {
    case village_obj::T_WINDMILL: x = WIND_X; y = WIND_HUB_Y; break;
    case village_obj::T_FRUIT_STALL: x = FRUIT_X; y = MARKET_BASE + 50; break;
    case village_obj::T_BASKET: x = BASKET_X; y = BASKET_Y + 16; break;
    case village_obj::T_FOUNTAIN: x = FOUNT_X; y = FOUNT_Y + 50; break;
    case village_obj::T_CLOCK: x = CLOCK_X; y = CLOCK_FACE_Y; break;
    case village_obj::T_BAKERY: x = BAKERY_X; y = MARKET_BASE + 50; break;
    case village_obj::T_FLOWER_SHOP: x = FLOWER_X; y = MARKET_BASE + 50; break;
    default: x = 500; y = 330; break;
    }
}

static bool puzzleTarget(int t)
{
    const State& s = st();
    switch (t)
    {
    case village_obj::T_WINDMILL: return !s.puzzleDone[0];
    case village_obj::T_FRUIT_STALL: case village_obj::T_BASKET: return !s.puzzleDone[1];
    case village_obj::T_FOUNTAIN: return !s.puzzleDone[2];
    case village_obj::T_CLOCK: return s.phase == C2_CLOCK_REPAIR && !s.clockRestored;
    default: return false;
    }
}

// ------------------------------------------------------------
// puzzle results
// ------------------------------------------------------------
static void gearFound(int id)
{
    State& s = st();
    if (s.gear[id]) return;                       // never collected twice
    s.gear[id] = true; s.puzzleDone[id] = true;
    g_lastGear = id;
    village_ui::flyGear(id, village_pz::rewardX(), village_pz::rewardY());
    audio::play(audio::SFX_FOUND);
    g_afterGear = 1.4f;
}

static void afterGearArrived()
{
    State& s = st();
    int id = g_lastGear;
    audio::play(audio::SFX_ALLFOUND);
    if (id == GEAR_GOLD)
    {
        village_fx::goldDust(WIND_X, WIND_HUB_Y);
        village_fx::sparkleBurst(WIND_X, WIND_HUB_Y, 40, true);
    }
    else if (id == GEAR_SILVER) village_fx::sparkleBurst(BASKET_X, BASKET_Y + 20, 40, false);
    else village_fx::sparkleBurst(FOUNT_X, FOUNT_Y + 60, 40, false);

    char buf[48];
    snprintf(buf, sizeof buf, "%s recovered!   %d / 3", GEAR_NAME[id], gearCount());
    if (gearCount() < 3) village_ui::toast(buf, "Keep exploring the village.", 3.5f);
    else village_ui::toast(buf, "All three gears are together!", 3.0f);
    (void)s;
}

static void beginClockRepair()
{
    g_pend = P_REPAIR;
    village_ui::startPageTurn();                               // the reader turns to the final page
}

static void openPage(int pz, int pend)
{
    State& s = st();
    s.phase = C2_PUZZLE_ACTIVE;
    if (!g_intro[pz]) { g_pend = pend; village_ui::startPageTurn(); }      // first visit: turn the page
    else village_pz::open((PuzzleId)pz);
}

// runs when the page turn is half way (the page is blank)
static void runPending()
{
    State& s = st();
    int p = g_pend; g_pend = P_NONE;
    switch (p)
    {
    case P_SCENE2: s.phase = C2_CLOCK_INTRODUCTION; s.scene = 2; village_story::start(village_story::S_CLOCK_INTRO); break;
    case P_SCENE3: s.phase = C2_CLOCK_INTRODUCTION; s.scene = 3; village_story::start(village_story::S_OWL); break;
    case P_OPEN_WIND:   g_intro[0] = true; village_pz::open(PZ_WINDMILL); village_story::start(village_story::S_PAGE_A); break;
    case P_OPEN_MARKET: g_intro[1] = true; village_pz::open(PZ_MARKET);   village_story::start(village_story::S_PAGE_B); break;
    case P_OPEN_FOUNT:  g_intro[2] = true; village_pz::open(PZ_FOUNTAIN); village_story::start(village_story::S_PAGE_C); break;
    case P_REPAIR:
        s.phase = C2_CLOCK_REPAIR; s.scene = 5;
        village_pz::open(PZ_CLOCK);
        village_story::start(village_story::S_REPAIR_BEGIN);
        break;
    case P_COMPLETE:
        s.phase = C2_COMPLETE; g_complete = true; g_completeT = 0;
        break;
    default: break;
    }
}

static void beginRestoration()
{
    State& s = st();
    s.phase = C2_RESTORATION; s.scene = 5; s.clockRestored = true; s.restoreT = 0;
    g_sfxBell = g_sfxWhirr = g_sfxRestore = g_sfxCheer = g_sceneEndStarted = false;
    g_tickT = 0;
}

static void handleSolved(int id)
{
    State& s = st();
    if (id == PZ_CLOCK) { for (int i = 0; i < 3; i++) s.slotFilled[i] = true; beginRestoration(); return; }
    if (id >= 0 && id <= 2) gearFound(id);
}

// ------------------------------------------------------------
// update
// ------------------------------------------------------------
void updateChapter2()
{
    State& s = st();
    float dt = pl::dt();
    s.time += dt;

    // ---- eased scalars driven by what has been solved ----
    float up = clamp01(dt * 0.9f);
    s.windSpeed     += ((s.gear[GEAR_GOLD] ? 1.0f : 0.0f) - s.windSpeed) * up;
    s.marketLife    += ((s.gear[GEAR_SILVER] ? 1.0f : 0.0f) - s.marketLife) * up;
    s.fountainFlow  += ((s.gear[GEAR_CRYSTAL] ? 1.0f : 0.0f) - s.fountainFlow) * up;
    bool restoring = s.phase == C2_RESTORATION || s.phase == C2_COMPLETE;
    s.clockLife     += (((restoring && s.restoreT > 0.3f) ? 1.0f : 0.0f) - s.clockLife) * clamp01(dt * 0.7f);
    s.worldLife     += (((restoring && s.restoreT > 1.2f) ? 1.0f : 0.0f) - s.worldLife) * clamp01(dt * 0.5f);
    s.windmillAngle += s.windSpeed * 55.0f * dt;
    s.gearSpin      += s.clockLife * 70.0f * dt;

    village_env::update(dt);
    village_obj::update(dt);
    village_chara::update(dt);
    village_fx::update(dt);
    village_pz::update(dt);
    village_story::update(dt);
    village_ui::update(dt);

    // windmill creaks to life: a few leaves of dust from the blades
    if (s.windSpeed > 0.5f && rnd() < dt * 2.0f) village_fx::goldDust(WIND_X + rnd(-60, 60), WIND_HUB_Y + rnd(-60, 60));

    // ---- puzzle events ----
    int solved = village_pz::takeSolved();
    if (solved >= 0) handleSolved(solved);
    if (s.phase == C2_PUZZLE_ACTIVE && !village_pz::isOpen() && g_pend == P_NONE && !village_ui::pageTurning()) s.phase = C2_EXPLORATION;     // closed or solved
    if (s.phase == C2_CLOCK_REPAIR && !village_pz::isOpen() && s.openPuzzle != PZ_NONE) s.openPuzzle = PZ_NONE;
    s.openPuzzle = village_pz::isOpen() ? village_pz::current() : PZ_NONE;

    // reward gear reaches the HUD, then the follow-up
    if (g_afterGear > 0) { g_afterGear -= dt; if (g_afterGear <= 0) { g_afterGear = -1; afterGearArrived(); } }

    // ---- story flow ----
    if (s.phase == C2_ARRIVAL && !village_story::active() && s.time > 2.6f && village_story::currentScene() == 0)
        village_story::start(village_story::S_ARRIVAL);

    if (village_ui::takePageTurnMid()) runPending();

    int fin = village_story::takeFinished();
    if (fin == village_story::S_ARRIVAL) { g_pend = village_story::skippingIntro() ? P_SCENE3 : P_SCENE2; village_ui::startPageTurn(); }
    else if (fin == village_story::S_CLOCK_INTRO) { g_pend = P_SCENE3; village_ui::startPageTurn(); }
    else if (fin == village_story::S_OWL)
    {
        s.phase = C2_EXPLORATION; s.scene = 4; g_idle = 0;
        village_ui::toast("Explore the village!", "Click the windmill, the market and the fountain.", 5.0f);
    }
    else if (fin == village_story::S_ENDING) g_doneT = 1.5f;

    // all three gears collected -> Scene 4 (only when nothing else is going on)
    if (s.phase == C2_EXPLORATION && gearCount() == 3 && g_afterGear < 0 && !village_ui::gearFlying() &&
        !village_story::active() && !village_pz::isOpen() && !village_ui::pageTurning() && g_pend == P_NONE)
        beginClockRepair();

    // ---- restoration sequence (time line) ----
    if (s.phase == C2_RESTORATION || s.phase == C2_COMPLETE)
    {
        s.restoreT += dt;
        float t = s.restoreT;
        if (t > 0.4f && !g_sfxWhirr) { g_sfxWhirr = true; audio::play(audio::SFX_WHIRR); }
        if (t > 1.2f && !g_sfxBell) { g_sfxBell = true; village_obj::ringBell(); audio::play(audio::SFX_BELL); }
        if (t > 1.6f && !g_sfxRestore) { g_sfxRestore = true; audio::play(audio::SFX_RESTORE); village_fx::sparkleBurst(CLOCK_X, CLOCK_FACE_Y, 60, true); }
        if (t > 2.6f && !g_sfxCheer) { g_sfxCheer = true; audio::play(audio::SFX_CELEBRATE); village_chara::celebrate(1.0f); village_fx::confetti(500, 580, 80); }
        if (s.phase == C2_RESTORATION)
        {
            g_tickT -= dt;
            if (t > 0.8f && g_tickT <= 0) { g_tickT = 1.0f; audio::play(audio::SFX_TICK); }
            if (t > 3.4f && !g_sceneEndStarted) { g_sceneEndStarted = true; village_story::start(village_story::S_ENDING); s.scene = 6; }
        }
        if (t > 2.6f)
        {
            g_confT -= dt;
            if (g_confT <= 0) { g_confT = 0.45f; village_fx::confetti(rnd(120, 880), 585, 7); }
        }
    }
    if (g_doneT > 0)
    {
        g_doneT -= dt;
        if (g_doneT <= 0) { g_doneT = -1; g_pend = P_COMPLETE; village_ui::startPageTurn(); village_ui::toast("", "", 0.01f); }
    }
    if (s.phase == C2_COMPLETE) g_completeT += dt;

    // ---- hover + cursor + idle hint ----
    g_hoverTarget = village_obj::T_NONE; g_hoverChar = -1;
    bool canClick = interactive();
    g_hoverLabel = 0;
    if (canClick)
    {
        float mx = mouseX(), my = mouseY();
        g_hoverChar = village_chara::hitTest(mx, my);
        if (g_hoverChar >= 0) g_hoverLabel = village_chara::name(g_hoverChar);
        else if (village_fx::pokeButterfly(mx, my, false)) g_hoverLabel = "Butterfly";
        else if (village_chara::pokeBird(mx, my, false)) g_hoverLabel = "Bird";
        else
        {
            g_hoverTarget = (int)village_obj::hitTest(mx, my);
            if (g_hoverTarget != village_obj::T_NONE) g_hoverLabel = village_obj::label((village_obj::Target)g_hoverTarget);
            else if (village_obj::houseHit(mx, my) >= 0) g_hoverLabel = "House";
            else g_hoverLabel = village_env::hover(mx, my);
        }
    }
    bool hotspot = g_hoverLabel != 0;
    bool overUi = village_pz::isOpen() || village_story::active() || s.phase == C2_COMPLETE;
    if (overUi) village_ui::setHover(village_pz::isOpen() || s.phase == C2_COMPLETE);
    else village_ui::setHover(hotspot || village_ui::backButtonHit(mouseX(), mouseY()));

    if (s.phase == C2_EXPLORATION && canClick)
    {
        g_idle += dt; g_hintT -= dt;
        if (g_idle > 14.0f && g_hintT <= 0)
        {
            g_hintT = 2.2f;
            int order[4] = { village_obj::T_WINDMILL, village_obj::T_BASKET, village_obj::T_FOUNTAIN, village_obj::T_CLOCK };
            for (int i = 0; i < 4; i++) if (puzzleTarget(order[i]) && !(order[i] == village_obj::T_CLOCK && gearCount() < 3))
            {
                float x, y; targetCentre(order[i], x, y);
                village_fx::sparkleBurst(x, y, 10, true);
                break;
            }
        }
    }
    if (g_walkT > 0) g_walkT -= dt;
}

// ------------------------------------------------------------
// draw
// ------------------------------------------------------------
void drawChapter2()
{
    State& s = st();

    village_env::drawBackground();
    village_env::drawRiverAndPaths();
    village_env::drawBridge();
    village_env::drawTreesBehind();

    village_obj::drawWindmill();
    for (int i = 0; i < 3; i++) village_obj::drawHouse(i);
    village_obj::drawClockTower();
    village_obj::drawMarket();
    village_obj::drawFountain();

    // soft glow on whatever can be clicked under the mouse
    if (g_hoverTarget != village_obj::T_NONE)
    {
        float x, y; targetCentre(g_hoverTarget, x, y);
        float k = 0.18f + 0.07f * std::sin(now() * 6.0f);
        bool puz = puzzleTarget(g_hoverTarget);
        glow(x, y, puz ? 80.0f : 55.0f, Col(1.0f, 0.92f, 0.55f, puz ? k * 1.6f : k));
    }

    village_chara::drawBirds();
    village_chara::drawAll();
    village_fx::drawButterflies(s.worldLife);
    village_env::drawForeground();
    village_env::drawStageFrame();

    village_ui::drawHUD(g_hoverLabel, pl::paused());

    village_pz::draw();
    village_story::draw();
    village_fx::drawFront();
    village_ui::drawBackButton();
    if (s.phase == C2_COMPLETE && !game::promptPending()) village_ui::drawComplete(g_completeT);   // the "continue?" question replaces this card in the START sequence
    village_ui::drawPageTurn();
}

// ------------------------------------------------------------
// input
// ------------------------------------------------------------
static const char* VILLAGER_LINE[] = {
    "Hello there!", "What a day!", "Good luck!", "Welcome!"
};

static void clickWorld(float x, float y)
{
    State& s = st();
    g_idle = 0;
    int who = village_chara::hitTest(x, y);
    if (who >= 0)
    {
        village_chara::setMood(who, village_chara::M_WAVE, 1.2f);
        audio::play(audio::SFX_CLICK);
        switch (who)
        {
        case village_chara::C_TOCK: village_chara::bubble(who, "Please find the gears!", 2.5f); break;
        case village_chara::C_OWL:  village_chara::bubble(who, "Each gear has its own puzzle.", 2.5f); break;
        case village_chara::C_FLICK: village_chara::bubble(who, "Let's keep exploring!", 2.2f); break;
        case village_chara::C_PIP:  village_chara::bubble(who, "Hop hop!", 2.0f); break;
        case village_chara::C_BAKER: village_chara::bubble(who, "Fresh bread!", 2.2f); break;
        case village_chara::C_FLORIST: village_chara::bubble(who, "Lovely flowers!", 2.2f); break;
        case village_chara::C_FRUITSELLER: village_chara::bubble(who, "Sweet fruit!", 2.2f); break;
        default: village_chara::bubble(who, VILLAGER_LINE[rndi(4)], 2.0f); break;
        }
        return;
    }

    if (village_fx::pokeButterfly(x, y, true)) { audio::play(audio::SFX_FLUTTER); return; }
    if (village_chara::pokeBird(x, y, true)) return;

    village_obj::Target t = village_obj::hitTest(x, y);
    if (t == village_obj::T_NONE)
    {
        int h = village_obj::houseHit(x, y);
        if (h >= 0)
        {
            village_obj::pokeHouse(h);
            village_fx::particles().mist(village_obj::houseX(h), village_obj::houseTop(h), 6);
            audio::play(audio::SFX_DOOR);
        }
        else village_env::poke(x, y);                 // flowers, trees, clouds, sun, river, grass...
        return;
    }
    village_obj::poke(t, x, y);
    audio::play(audio::SFX_CLICK);

    switch (t)
    {
    case village_obj::T_WINDMILL:
        if (!s.puzzleDone[0]) openPage(PZ_WINDMILL, P_OPEN_WIND);
        else village_ui::toast("The windmill is turning again", "", 2.0f);
        break;
    case village_obj::T_FRUIT_STALL:
    case village_obj::T_BASKET:
        if (!s.puzzleDone[1]) openPage(PZ_MARKET, P_OPEN_MARKET);
        break;
    case village_obj::T_FOUNTAIN:
        if (!s.puzzleDone[2]) openPage(PZ_FOUNTAIN, P_OPEN_FOUNT);
        break;
    case village_obj::T_CLOCK:
        if (s.phase == C2_CLOCK_REPAIR && !s.clockRestored) village_pz::open(PZ_CLOCK);
        else if (gearCount() < 3)
        {
            char buf[48]; snprintf(buf, sizeof buf, "The clock needs all three gears   %d / 3", gearCount());
            village_ui::toast(buf, "Find them in the windmill, the market and the fountain.", 3.5f);
        }
        break;
    default: break;
    }
}

bool handleChapter2Mouse(float x, float y)
{
    State& s = st();
    if (s.phase == C2_COMPLETE)
    {
        if (game::promptPending()) return true;
        int c = village_ui::completeClick(x, y);
        if (c == 1) { startBookClose(); }
        else if (c == 2) { startBookAnimation(); }       // replay: the book re-opens and the chapter restarts
        return true;
    }
    if (pl::paused()) return true;
    if (village_ui::pageTurning() || g_pend != P_NONE) return true;
    if (village_story::panelHit(x, y)) return village_story::click(x, y);      // the narration page can be read over a puzzle
    if (village_pz::isOpen()) return village_pz::click(x, y);
    if (village_story::active()) return true;
    if (s.phase == C2_RESTORATION) return true;
    if (!interactive()) return true;
    clickWorld(x, y);
    return true;
}

void handleChapter2MouseMove(float x, float y)
{
    pl::setMouse(x, y);
    village_pz::mouseMove(x, y);
}

void handleChapter2Keyboard(unsigned char key)
{
    State& s = st();
    if (key == 'p' || key == 'P') { pl::setPaused(!pl::paused()); return; }
    if (key == 'm' || key == 'M') { audio::toggleMute(); return; }
    if (pl::paused() || village_ui::pageTurning()) return;

    if (key == ' ' || key == 13)
    {
        if (village_story::active()) village_story::advance();
        return;
    }
    if (key == 's' || key == 'S') { if (village_story::active()) village_story::skipScene(); return; }
    if (key == 'r' || key == 'R')
    {
        if (s.phase == C2_COMPLETE) { startBookAnimation(); return; }
        if (village_pz::isOpen()) { village_pz::restart(); return; }
        if (village_story::active()) { village_story::restartScene(); return; }
        village_ui::toast("R replays the open puzzle or the current scene", "Open a puzzle first.", 2.5f);
    }
}

void handleChapter2SpecialKey(int key)
{
    if (pl::paused() || !interactive()) return;
    if (key == GLUT_KEY_LEFT) { village_chara::moveHero(-1, 0.035f); g_idle = 0; }
    else if (key == GLUT_KEY_RIGHT) { village_chara::moveHero(1, 0.035f); g_idle = 0; }
}

bool isChapter2Complete() { return g_complete; }

bool chapter2BackButtonHit(float x, float y) { return village_ui::backButtonHit(x, y); }

// ESC: close the open puzzle first, then un-pause; otherwise leave it to main (back to menu)
bool chapter2Escape()
{
    if (village_pz::isOpen()) { village_pz::close(); village_ui::toast("", "", 0.01f); return true; }
    if (pl::paused()) { pl::setPaused(false); return true; }
    return false;
}

const Chapter& chapter2()
{
    static const Chapter c = {
        "Chapter 2: The Paper Village",
        startChapter2,
        updateChapter2,
        drawChapter2,
        handleChapter2Mouse,
        handleChapter2MouseMove,
        handleChapter2Keyboard,
        handleChapter2SpecialKey,
        chapter2BackButtonHit,
        isChapter2Complete,
        chapter2Escape
    };
    return c;
}
