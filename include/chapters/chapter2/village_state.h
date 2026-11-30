// ============================================================
// village_state.h - everything Chapter 2 remembers.
// One struct, reset by startChapter2(); no Chapter 1 state is touched.
// ============================================================
#ifndef VILLAGE_STATE_H
#define VILLAGE_STATE_H

namespace village
{
    enum Phase
    {
        C2_ARRIVAL,            // Scene 1 dialogue
        C2_CLOCK_INTRODUCTION, // Scene 2 dialogue
        C2_EXPLORATION,        // Scene 3: free exploration
        C2_PUZZLE_ACTIVE,      // a puzzle overlay is open
        C2_CLOCK_REPAIR,       // Scene 4: final placement
        C2_RESTORATION,        // the clock restarts, village wakes up
        C2_COMPLETE            // Scene 5: completion panel
    };

    enum GearId { GEAR_GOLD = 0, GEAR_SILVER = 1, GEAR_CRYSTAL = 2 };
    enum PuzzleId { PZ_NONE = -1, PZ_WINDMILL = 0, PZ_MARKET = 1, PZ_FOUNTAIN = 2, PZ_CLOCK = 3 };

    struct State
    {
        Phase phase;
        int   scene;                // 1..5, shown in the HUD
        bool  gear[3];              // collected (never twice)
        bool  puzzleDone[3];        // windmill / market / fountain solved
        bool  slotFilled[3];        // clock mechanism slots (indexed by GearId)
        bool  clockRestored;
        PuzzleId openPuzzle;

        // eased animation scalars (0..1 unless noted)
        float time;                 // scene clock
        float windmillAngle;        // degrees
        float windSpeed;            // 0..1 -> windmill rotation speed
        float fountainFlow;         // frozen -> flowing
        float marketLife;           // lanterns / fruit bounce after silver gear
        float clockLife;            // clock hands / gears / crystal / bell
        float worldLife;            // birds, flowers, flags, villagers
        float celebrate;            // celebration particles
        float gearSpin;             // degrees, clock mechanism
        float bellSwing;            // angle driven by clockLife
        float restoreT;             // seconds since restoration began
    };

    State& st();
    void  resetState();
    int   gearCount();
}

#endif
