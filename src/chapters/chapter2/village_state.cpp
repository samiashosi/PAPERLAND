#include "chapters/chapter2/village_state.h"

namespace village
{
static State g_state;

State& st() { return g_state; }

void resetState()
{
    State s = State();
    s.phase = C2_ARRIVAL;
    s.scene = 1;
    for (int i = 0; i < 3; i++) { s.gear[i] = false; s.puzzleDone[i] = false; s.slotFilled[i] = false; }
    s.clockRestored = false;
    s.openPuzzle = PZ_NONE;
    s.time = s.windmillAngle = s.windSpeed = s.fountainFlow = 0.0f;
    s.marketLife = s.clockLife = s.worldLife = s.celebrate = 0.0f;
    s.gearSpin = s.bellSwing = s.restoreT = 0.0f;
    g_state = s;
}

int gearCount() { return (g_state.gear[0] ? 1 : 0) + (g_state.gear[1] ? 1 : 0) + (g_state.gear[2] ? 1 : 0); }
}
