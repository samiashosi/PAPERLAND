// ============================================================
// castle_state.h - Chapter 3 state machine and animation scalars.
// Everything the chapter remembers lives in one struct so a restart
// (or re-entering the chapter) is a single resetState() call.
// ============================================================
#ifndef CASTLE_STATE_H
#define CASTLE_STATE_H

namespace castle
{
    enum Phase
    {
        CASTLE_UNFOLDING,      // castle is emerging from the pages
        INTRODUCTION,          // Flick, Pip and Tock enter (Scene 1)
        BRIDGE_CLOSED,         // drawbridge awaits the click (Scene 2)
        BRIDGE_OPENING,        // drawbridge animation is playing
        DRAGON_ENCOUNTER,      // dragon appears (Scene 3)
        TREASURE_WAITING,      // treasure chest is available (Scene 4)
        TREASURE_OPENING,      // chest opens
        CASTLE_AWAKENING,      // magical effects activate (Scene 5)
        PORTAL_APPEARING,      // portal appears, everybody celebrates (Scene 6)
        CHAPTER_COMPLETED      // closing transition
    };

    struct State
    {
        Phase phase;
        float time;            // seconds since the chapter started
        float phaseT;          // seconds in the current phase

        float unfold;          // 0..1 pop-up sequence of the whole scene
        float camZoom;         // camera scale around the castle
        float bridge;          // 0 raised .. 1 lowered
        bool  bridgeDone;
        float chestReveal;     // 0 hidden behind the rocks .. 1 revealed
        float chestOpen;       // 0 closed .. 1 lid fully open
        bool  chestOpened;
        float awaken;          // 0 asleep .. 1 fully awake (windows, towers, flags)
        float light;           // lighting: 0 soft twilight .. 1 bright magical light
        float portal;          // 0 hidden .. 1 fully open
        float dragonFire;      // seconds of fire left
        bool  dragonOut;       // dragon has entered the scene
        float fade;            // 0..1 white fade of the ending
        float endCard;         // 0..1 "PAPERLAND - THE END"
        bool  complete;        // chapter finished (menu unlock / navigation)
    };

    State& st();
    void resetState();
    void setPhase(Phase p);
    const char* phaseName(Phase p);
}

#endif
