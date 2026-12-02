#include "chapters/chapter3/castle_state.h"

namespace castle
{
static State g_state;

State& st() { return g_state; }

void resetState()
{
    State& s = g_state;
    s.phase = CASTLE_UNFOLDING; s.time = 0; s.phaseT = 0;
    s.unfold = 0; s.camZoom = 0.80f;
    s.bridge = 0; s.bridgeDone = false;
    s.chestReveal = 0; s.chestOpen = 0; s.chestOpened = false;
    s.awaken = 0; s.light = 0; s.portal = 0;
    s.dragonFire = 0; s.dragonOut = false;
    s.fade = 0; s.endCard = 0; s.complete = false;
}

void setPhase(Phase p) { g_state.phase = p; g_state.phaseT = 0; }

const char* phaseName(Phase p)
{
    static const char* n[] = { "CASTLE_UNFOLDING", "INTRODUCTION", "BRIDGE_CLOSED", "BRIDGE_OPENING", "DRAGON_ENCOUNTER",
                               "TREASURE_WAITING", "TREASURE_OPENING", "CASTLE_AWAKENING", "PORTAL_APPEARING", "CHAPTER_COMPLETED" };
    return n[(int)p];
}
}
