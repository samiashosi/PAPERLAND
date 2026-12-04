// ============================================================
// castle_state.h - Chapter 3 state: current phase, room, puzzle
// progress and animation scalars.  One struct, one resetState().
// ============================================================
#ifndef CASTLE_STATE_H
#define CASTLE_STATE_H

namespace castle
{
    enum Phase
    {
        CASTLE_UNFOLDING,              // the castle pops out of the pages
        CASTLE_EXTERIOR,               // Scene 1: the castle that moves, bell, drawbridge
        HALL_OF_IMPOSSIBLE_THINGS,     // Scene 2: portraits and the riddle
        LIBRARY_OF_LOST_MEMORIES,      // Scene 3: floating books, page-order puzzle
        UPSIDE_DOWN_TOWER,             // Scene 4: gears, mirrors and the pendulum
        FINAL_PAGE,                    // Scene 5: the dragon confronted
        DRAGON_REVELATION,             // the truth + writing the castle's ending
        CASTLE_TRANSFORMATION,         // the castle remembers its story
        CHAPTER_COMPLETED,             // the surprise ending
        PAPERLAND_CLOSING              // the book closes
    };

    enum Room { RM_EXTERIOR, RM_HALL, RM_LIBRARY, RM_TOWER, RM_TERRACE };

    struct State
    {
        Phase phase;
        Room  room;
        float time, phaseT;

        float unfold;          // pop-up of the exterior
        float camZoom;         // camera scale
        float bridge;          // 0 raised .. 1 lowered
        bool  bridgeDone;
        int   bellRings;

        bool  introDone[4];    // dialogue of exterior / hall / library / tower already played
        bool  puzzleDone[3];   // portrait riddle, page order, tower mechanism
        bool  fragment[3];     // Story Fragments collected
        bool  symbol[3];       // Courage, Friendship, Wisdom activated
        bool  towerOpen;       // hidden door behind the pendulum
        bool  hallDoorOpen;    // hidden passage in the hall
        bool  libStairOpen;

        float light;           // 0 soft twilight .. 1 bright magical light
        float awaken;          // windows / flags / magic of the awakened castle
        float transform;       // 0..1 castle transformation
        float folded;          // 0..1 castle folded into a page illustration
        float fade;            // white fade
        float endCard;         // "PAPERLAND - The End... or is it?"
        bool  complete;
    };

    State& st();
    void resetState();
    void setPhase(Phase p);
    const char* phaseName(Phase p);
    int fragmentCount();
}

#endif
