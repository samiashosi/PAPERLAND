// ============================================================
// chapter3.cpp - the director of Chapter 3 (The Magical Castle).
// Phase machine: CASTLE_UNFOLDING -> INTRODUCTION -> BRIDGE_CLOSED ->
// BRIDGE_OPENING -> DRAGON_ENCOUNTER -> TREASURE_WAITING ->
// TREASURE_OPENING -> CASTLE_AWAKENING -> PORTAL_APPEARING ->
// CHAPTER_COMPLETED (camera pulls away, white fade, book closes).
// Everything is time based on pl::dt().
// ============================================================
#include <GL/freeglut.h>
#include <cmath>

#include "chapters/chapter3/chapter3.h"
#include "chapters/chapter3/castle_characters.h"
#include "chapters/chapter3/castle_effects.h"
#include "chapters/chapter3/castle_environment.h"
#include "chapters/chapter3/castle_interactions.h"
#include "chapters/chapter3/castle_layout.h"
#include "chapters/chapter3/castle_objects.h"
#include "chapters/chapter3/castle_state.h"
#include "chapters/chapter3/castle_story.h"
#include "shared/audio.h"
#include "shared/book_animation.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle;

static bool  g_complete = false;
static int   g_step = 0;                 // sub-step inside the current phase
static bool  g_fast = false;             // fast-forward the unfolding
static bool  g_heroesIn = false, g_dragonIn = false, g_closeStarted = false;
static bool  g_chestReady = false;       // the chest may be opened (Scene 4 text has been read)
static bool  g_portalReady = false;      // portal can be clicked
static float g_portalWait = 0.0f;
static float g_idle = 0.0f;
static float g_zoomT = 0.0f;
static float g_flutterT = 0.0f, g_confT = 0.0f;
static castle_ui::Target g_hover = castle_ui::T_NONE;
static int   g_hoverHero = -1;
static const char* g_label = 0;

static const float HERO_STOP[3] = { 420.0f, 360.0f, 300.0f };       // Flick, Pip, Tock before the bridge
static const float HERO_CHEST[3] = { 640.0f, 700.0f, 756.0f };      // beside the treasure

static void enter(Phase p) { setPhase(p); g_step = 0; }

static float lightTarget()
{
    switch (st().phase)
    {
    case CASTLE_UNFOLDING: case INTRODUCTION: case BRIDGE_CLOSED: return 0.0f;
    case BRIDGE_OPENING: return 0.08f;
    case DRAGON_ENCOUNTER: return 0.25f;          // slightly brighter when the dragon appears
    case TREASURE_WAITING: return g_chestReady ? 0.45f : 0.30f;
    case TREASURE_OPENING: return 0.65f;          // golden glow
    case CASTLE_AWAKENING: return 0.9f;
    case PORTAL_APPEARING: return 1.0f;
    default: return 1.0f;
    }
}

void startChapter3()
{
    resetState();
    g_complete = false; g_step = 0; g_fast = false; g_heroesIn = g_dragonIn = g_closeStarted = false;
    g_chestReady = g_portalReady = false; g_portalWait = 0; g_idle = 0; g_zoomT = 0; g_flutterT = 0; g_confT = 0;
    g_hover = castle_ui::T_NONE; g_hoverHero = -1; g_label = 0;
    seedRandom(3030);
    castle_env::init();
    castle_obj::init();
    castle_chara::init();
    castle_fx::init();
    castle_story::init();
    castle_ui::init();
    audio::startMusic();
}

static bool interactive()
{
    const State& s = st();
    return !castle_story::active() && s.phase != CASTLE_UNFOLDING && s.phase != INTRODUCTION &&
           s.phase != BRIDGE_OPENING && s.phase != TREASURE_OPENING && s.phase != CHAPTER_COMPLETED;
}


using namespace castle_chara;

static void beginHeroesToChest()
{
    walkTo(C_TOCK, HERO_CHEST[2], 120);
    walkTo(C_PIP, HERO_CHEST[1], 115);
    walkTo(C_FLICK, HERO_CHEST[0], 110);
}

static void startScene(int sc) { castle_story::start(sc); }

// ------------------------------------------------------------
// update
// ------------------------------------------------------------
static void updateHover()
{
    float mx = mouseX(), my = mouseY();
    g_hoverHero = -1;
    g_hover = castle_ui::T_NONE; g_label = 0;
    if (pl::paused() || castle_story::panelHit(mx, my) || castle_ui::backButtonHit(mx, my)) { castle_ui::setHover(castle_ui::backButtonHit(mx, my)); return; }
    if (!interactive() && st().phase != PORTAL_APPEARING) { castle_ui::setHover(false); return; }
    g_hover = castle_ui::hitTest(mx, my, &g_hoverHero);
    g_label = castle_ui::targetLabel(g_hover, g_hoverHero);
    if (!g_label) g_label = castle_env::hover(mx, my);
    bool click = g_hover != castle_ui::T_NONE || g_label != 0;
    castle_ui::setHover(click);
}

void updateChapter3()
{
    State& s = st();
    float dt = pl::dt();
    s.time += dt; s.phaseT += dt;
    g_idle += dt;

    castle_env::update(dt);
    castle_obj::update(dt);
    castle_chara::update(dt);
    castle_fx::update(dt);
    castle_story::update(dt);
    castle_ui::update(dt);
    updateHover();

    // lighting follows the story
    s.light += (lightTarget() - s.light) * clamp01(dt * 0.9f);

    int done = castle_story::takeFinished();

    switch (s.phase)
    {
    case CASTLE_UNFOLDING:
    {
        s.unfold = clamp01(s.unfold + dt / (g_fast ? 3.0f : 11.0f));
        // step 11: the heroes enter along the path
        if (!g_heroesIn && s.unfold >= 0.86f)
        {
            g_heroesIn = true;
            walkTo(C_FLICK, HERO_STOP[0], 95); walkTo(C_PIP, HERO_STOP[1], 90); walkTo(C_TOCK, HERO_STOP[2], 85);
            audio::play(audio::SFX_PAGE);
        }
        // step 12: the dragon flies in
        if (!g_dragonIn && s.unfold >= 0.96f) { g_dragonIn = true; s.dragonOut = true; dragonEnter(); }
        if (s.unfold >= 1.0f) { s.unfold = 1.0f; g_zoomT = 0; enter(INTRODUCTION); }
        s.camZoom = lerp(0.80f, 0.86f, s.unfold);
        break;
    }
    case INTRODUCTION:
    {
        g_zoomT += dt;
        float z = smooth(clamp01(g_zoomT / 3.5f));
        s.camZoom = lerp(0.86f, 1.0f, z);
        if (g_step == 0 && allArrived() && z > 0.95f)
        {
            g_step = 1;
            face(C_FLICK, 1); face(C_PIP, 1); face(C_TOCK, 1);
            lookAt(500, 340);
            setMood(C_PIP, M_SURPRISE, 1.4f);
            startScene(castle_story::S_JOURNEY);
        }
        if (done == castle_story::S_JOURNEY)
        {
            enter(BRIDGE_CLOSED);
            setMood(C_PIP, M_SURPRISE, 1.4f);
            startScene(castle_story::S_ENTRANCE);
        }
        break;
    }
    case BRIDGE_CLOSED:
        s.camZoom = 1.0f;
        if (done == castle_story::S_ENTRANCE) { g_idle = 0; setMood(C_TOCK, M_THINK, 2.0f); }
        break;
    case BRIDGE_OPENING:
        s.bridge = clamp01(s.bridge + dt / 2.8f);
        if (rnd() < dt * 18) castle_fx::particles().mist(CX + rnd(-40, 40), 238, 1);
        if (s.bridge >= 1.0f)
        {
            s.bridge = 1.0f; s.bridgeDone = true;
            audio::play(audio::SFX_DOOR);
            castle_fx::sparkleBurst(CX, 190, 22, true);
            castle_obj::flagFlutter(1.0f);
            enter(DRAGON_ENCOUNTER);
        }
        break;
    case DRAGON_ENCOUNTER:
        if (g_step == 0 && s.phaseT > 1.0f)
        {
            g_step = 1;
            lookAt(castle_chara::posX(C_DRAGON), 480);
            setMood(C_PIP, M_SURPRISE, 1.4f); setMood(C_TOCK, M_SURPRISE, 1.4f);
            startScene(castle_story::S_DRAGON);
        }
        // after Pip's and Tock's reactions the guardian greets them
        if (g_step == 1 && castle_story::active() && castle_story::currentScene() == castle_story::S_DRAGON &&
            castle_story::lineIndex() == 2 && !g_dragonIn) {}
        if (done == castle_story::S_DRAGON) enter(TREASURE_WAITING);
        break;
    case TREASURE_WAITING:
        // Scene 4 first half: the rocks slide away, Tock spots the chest, everybody walks over
        if (g_step == 0)
        {
            g_step = 1;
            beginHeroesToChest();
        }
        if (g_step == 1)
        {
            if (s.phaseT > 1.0f) s.chestReveal = clamp01(s.chestReveal + dt * 0.7f);
            if (s.phaseT > 1.0f && s.chestReveal < 0.05f) audio::play(audio::SFX_TREE);
            if (allArrived() && s.chestReveal >= 0.98f)
            {
                g_step = 2;
                face(C_FLICK, 1); face(C_PIP, 1); face(C_TOCK, 1);
                setMood(C_TOCK, M_POINT, 3.0f);
                startScene(castle_story::S_CHEST_FOUND);
            }
        }
        if (done == castle_story::S_CHEST_FOUND) { g_chestReady = true; g_idle = 0; g_step = 3; }
        break;
    case TREASURE_OPENING:
        s.chestOpen = clamp01(s.chestOpen + dt / 1.6f);
        if (g_step == 0)
        {
            g_step = 1;
            audio::play(audio::SFX_CHEST);
            castle_fx::sparkleBurst(CHEST_X, CHEST_Y + 40, 40, true);
            castle_fx::goldRising(CHEST_X, CHEST_Y + 40, 40);
            setMood(C_PIP, M_SURPRISE, 1.5f); setMood(C_TOCK, M_HAPPY, 1.5f);
        }
        if (s.chestOpen >= 1.0f && !s.chestOpened) { s.chestOpened = true; audio::play(audio::SFX_SPARKLE); }
        if (g_step == 1 && s.phaseT > 1.9f)
        {
            g_step = 2;
            startScene(castle_story::S_CHEST_OPENED);
        }
        if (done == castle_story::S_CHEST_OPENED) enter(CASTLE_AWAKENING);
        break;
    case CASTLE_AWAKENING:
        s.awaken = clamp01(s.awaken + dt / 8.0f);
        g_flutterT += dt;
        if (g_flutterT > 1.2f) { g_flutterT = 0; castle_obj::flagFlutter(0.4f); castle_fx::sparkleBurst(rnd(300, 700), rnd(300, 470), 8, rnd() < 0.5f); }
        if (g_step == 0 && s.phaseT > 0.3f)
        {
            g_step = 1;
            audio::play(audio::SFX_ALLFOUND);
            dragonCelebrate(true);
            lookAt(CX, 340);
            setMood(C_PIP, M_HAPPY, 2.0f);
            castle_fx::shootingStar();
            startScene(castle_story::S_AWAKENING);
        }
        if (g_step == 1 && s.phaseT > 1.5f) { g_step = 2; dragonBreatheFire(); }
        if (done == castle_story::S_AWAKENING) g_step = 3;
        if (g_step == 3 && s.awaken >= 0.999f) { s.awaken = 1.0f; enter(PORTAL_APPEARING); }
        break;
    case PORTAL_APPEARING:
        s.portal = clamp01(s.portal + dt / 3.0f);
        if (g_step == 0 && s.phaseT > 0.8f)
        {
            g_step = 1;
            audio::play(audio::SFX_SPARKLE);
            walkTo(C_FLICK, 330, 90); walkTo(C_PIP, 270, 90); walkTo(C_TOCK, 390, 90);
        }
        if (g_step == 1 && allArrived() && s.portal > 0.6f)
        {
            g_step = 2;
            lookAt(PORTAL_X, PORTAL_Y);
            setMood(C_PIP, M_SURPRISE, 1.2f);
            startScene(castle_story::S_PORTAL);
        }
        if (done == castle_story::S_PORTAL)
        {
            g_step = 3; g_portalReady = true; g_portalWait = 0;
            celebrate(1.0f); dragonCelebrate(true);
            audio::play(audio::SFX_CELEBRATE);
            castle_fx::confetti(500, 380, 40);
        }
        if (g_step == 3)
        {
            g_portalWait += dt;
            g_confT += dt;
            if (g_confT > 1.5f) { g_confT = 0; castle_fx::confetti(rnd(250, 750), rnd(300, 450), 14); }
            if (g_portalWait > 12.0f) { enter(CHAPTER_COMPLETED); }          // gentle auto-continue
        }
        break;
    case CHAPTER_COMPLETED:
    {
        float t = s.phaseT;
        celebrate(clamp01(1.0f - t / 4.0f));
        s.camZoom = lerp(1.0f, 0.55f, easeInOutCubic(clamp01(t / 6.0f)));        // the camera slowly moves away
        s.fade = stage(t, 2.8f, 5.8f);
        s.endCard = stage(t, 5.8f, 7.2f);
        if (t > 5.8f) { s.complete = true; g_complete = true; }
        if (t > 10.0f && !g_closeStarted) { g_closeStarted = true; startBookClose(); }
        break;
    }
    }
}

// ------------------------------------------------------------
// draw
// ------------------------------------------------------------
static const char* hintText()
{
    const State& s = st();
    if (castle_story::active() || pl::paused()) return 0;
    if (s.phase == BRIDGE_CLOSED) return "Click the drawbridge to lower it";
    if (s.phase == TREASURE_WAITING && g_chestReady) return "Click the treasure chest";
    if (s.phase == PORTAL_APPEARING && g_portalReady) return "Click the magical portal";
    if (s.phase == TREASURE_WAITING && g_step >= 3 && g_idle > 8.0f) return "Click the treasure chest";
    return 0;
}

void drawChapter3()
{
    State& s = st();

    scissor(L, B, R, T);
    glPushMatrix();
    glTranslatef(500, 343, 0);
    glScalef(s.camZoom, s.camZoom, 1);
    glTranslatef(-500, -343, 0);

    castle_env::drawSky();
    castle_fx::drawStars(stage(s.unfold, 0.0f, 0.12f));
    castle_env::drawMoonAndClouds();
    castle_env::drawMountains();
    castle_env::drawForest();
    castle_env::drawGround();
    castle_obj::drawCastle();
    castle_obj::drawBridge();
    castle_obj::drawChest();
    castle_env::drawRocksAndChestCover();
    castle_env::drawForeground();

    // soft glow on whatever can be clicked
    if (g_hover == castle_ui::T_BRIDGE || g_hover == castle_ui::T_CHEST || g_hover == castle_ui::T_PORTAL || g_hover == castle_ui::T_DRAGON)
    {
        float x = 500, y = 260, r = 70;
        if (g_hover == castle_ui::T_CHEST) { x = CHEST_X; y = CHEST_Y + 20; r = 60; }
        else if (g_hover == castle_ui::T_PORTAL) { x = PORTAL_X; y = PORTAL_Y; r = 110; }
        else if (g_hover == castle_ui::T_DRAGON) { x = castle_chara::posX(C_DRAGON); y = castle_chara::posY(C_DRAGON); r = 90; }
        glow(x, y, r, Col(1.0f, 0.92f, 0.55f, 0.16f + 0.07f * std::sin(now() * 6.0f)));
    }

    castle_fx::drawPortal();
    castle_chara::drawHeroes();
    castle_chara::drawDragon();
    castle_fx::drawFlames();
    castle_fx::drawRipples();
    castle_fx::drawParticles();
    castle_fx::drawLightOverlay();
    glPopMatrix();

    castle_env::drawStageFrame();
    castle_ui::drawHUD(g_label, hintText(), pl::paused());
    castle_story::draw();
    castle_ui::drawBackButton();
    if (s.phase == CHAPTER_COMPLETED) castle_ui::drawEnding(s.fade, s.endCard);
}

// ------------------------------------------------------------
// input
// ------------------------------------------------------------
static void clickWorld(float x, float y)
{
    State& s = st();
    g_idle = 0;
    int hero = -1;
    castle_ui::Target t = castle_ui::hitTest(x, y, &hero);
    switch (t)
    {
    case castle_ui::T_PORTAL:
        if (s.phase == PORTAL_APPEARING && g_portalReady) { audio::play(audio::SFX_SUCCESS); castle_fx::sparkleBurst(PORTAL_X, PORTAL_Y, 40, true); enter(CHAPTER_COMPLETED); }
        else castle_fx::sparkleBurst(PORTAL_X, PORTAL_Y, 14, false);
        return;
    case castle_ui::T_DRAGON:
        dragonBreatheFire();
        castle_fx::sparkleBurst(castle_chara::posX(C_DRAGON), castle_chara::posY(C_DRAGON), 10, false);
        return;
    case castle_ui::T_CHEST:
        if (s.phase == TREASURE_WAITING && g_chestReady && !s.chestOpened) { g_chestReady = false; enter(TREASURE_OPENING); }
        else { castle_obj::chestPoke(); castle_ui::toast("Not just yet - listen to your friends first!", 2.0f); }
        return;
    case castle_ui::T_BRIDGE:
        if (s.phase == BRIDGE_CLOSED && !s.bridgeDone) { audio::play(audio::SFX_MECH); castle_obj::flagFlutter(0.6f); enter(BRIDGE_OPENING); }
        else { castle_obj::bridgePoke(); audio::play(audio::SFX_CLICK); }
        return;
    case castle_ui::T_HERO:
        heroPoke(hero);
        return;
    case castle_ui::T_CASTLE:
        castle_obj::flagFlutter(0.8f);
        castle_fx::sparkleBurst(x, y, 8, s.awaken > 0.5f);
        audio::play(audio::SFX_CLICK);
        return;
    default: break;
    }
    // somebody tapped the rocks before the chest is allowed to open
    if (inRect(x, y, CHEST_X - 70, CHEST_Y - 20, CHEST_X + 70, CHEST_Y + 40) && !s.chestOpened)
    {
        castle_ui::toast("Something may be hidden over there...", 2.0f);
        castle_env::poke(x, y);
        return;
    }
    castle_env::poke(x, y);
}

bool handleChapter3Mouse(float x, float y)
{
    State& s = st();
    if (s.phase == CHAPTER_COMPLETED) return true;
    if (pl::paused()) return true;
    if (castle_story::panelHit(x, y)) return castle_story::click(x, y);
    if (castle_story::active()) return true;
    if (s.phase == CASTLE_UNFOLDING) { g_fast = true; return true; }
    if (!interactive() && !(s.phase == PORTAL_APPEARING)) return true;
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
    if (key == ' ' || key == 13)
    {
        if (castle_story::active()) castle_story::advance();
        else if (s.phase == CASTLE_UNFOLDING) g_fast = true;
        return;
    }
    if (key == 'r' || key == 'R') startChapter3();           // reset the chapter's progress
}

void handleChapter3SpecialKey(int) {}

bool isChapter3Complete() { return g_complete; }
bool chapter3BackButtonHit(float x, float y) { return castle_ui::backButtonHit(x, y); }
bool chapter3Escape()
{
    if (pl::paused()) { pl::setPaused(false); return true; }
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
