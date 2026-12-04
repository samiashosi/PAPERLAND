#include "chapters/chapter3/castle_state.h"

namespace castle
{
static State g_state;

State& st() { return g_state; }

void resetState()
{
    State& s = g_state;
    s.phase = CASTLE_UNFOLDING; s.room = RM_EXTERIOR; s.time = 0; s.phaseT = 0;
    s.unfold = 0; s.camZoom = 0.80f;
    s.bridge = 0; s.bridgeDone = false; s.bellRings = 0;
    for (int i = 0; i < 4; i++) s.introDone[i] = false;
    for (int i = 0; i < 3; i++) { s.puzzleDone[i] = false; s.fragment[i] = false; s.symbol[i] = false; }
    s.towerOpen = false; s.hallDoorOpen = false; s.libStairOpen = false;
    s.light = 0; s.awaken = 0; s.transform = 0; s.folded = 0;
    s.fade = 0; s.endCard = 0; s.complete = false;
}

void setPhase(Phase p) { g_state.phase = p; g_state.phaseT = 0; }

const char* phaseName(Phase p)
{
    static const char* n[] = { "CASTLE_UNFOLDING", "CASTLE_EXTERIOR", "HALL_OF_IMPOSSIBLE_THINGS", "LIBRARY_OF_LOST_MEMORIES",
                               "UPSIDE_DOWN_TOWER", "FINAL_PAGE", "DRAGON_REVELATION", "CASTLE_TRANSFORMATION",
                               "CHAPTER_COMPLETED", "PAPERLAND_CLOSING" };
    return n[(int)p];
}

int fragmentCount() { int n = 0; for (int i = 0; i < 3; i++) if (g_state.fragment[i]) n++; return n; }
}
