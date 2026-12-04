// ============================================================
// castle_dialogue.h - every line of Chapter 3: the story scenes and
// the short optional banter triggered by hidden interactions.
// A line can carry an event that the chapter director performs when
// the line appears (ev) or when the player moves past it (evEnd).
// ============================================================
#ifndef CASTLE_DIALOGUE_H
#define CASTLE_DIALOGUE_H

namespace castle_dlg
{
    enum Scene
    {
        SC_NONE = 0,
        SC_EXT_ARRIVAL,        // the castle that moves + the dragon's warning
        SC_HALL_ENTER,         // moving chair, talking portrait
        SC_HALL_RIDDLE,        // the portrait's riddle
        SC_HALL_SOLVED,
        SC_LIB_ENTER,          // floating books, the dragon on the shelf
        SC_LIB_MEMORY,         // the memory of the dragon beside the castle
        SC_TOWER_ENTER,        // gravity
        SC_TOWER_SOLVED,       // the blank page
        SC_CONFRONT,           // Scene 5: the dragon is confronted
        SC_REVEAL,             // the big revelation
        SC_SYMBOLS_INTRO,      // the castle needs a new ending
        SC_SYMBOLS_DONE,       // "every good story needs cake"
        SC_SURPRISE            // the surprise ending
    };

    enum Ev
    {
        EV_NONE = 0,
        EV_TOWER_MOVE, EV_DRAGON_TOWER, EV_DRAGON_VANISH,
        EV_CHAIR_MOVE, EV_PORTRAIT_WAKE,
        EV_BOOK_HIT, EV_DRAGON_SHELF,
        EV_FLOAT_UP, EV_GRAVITY_NORMAL, EV_FRAGMENTS_COMBINE,
        EV_DRAGON_LOWER, EV_SHOW_SYMBOLS, EV_LAUGH, EV_DRAGON_SMILE,
        EV_FOLD, EV_STAR_APPEAR, EV_STAR_VANISH, EV_BOOK_CLOSE,
        EV_MEMORY_BEGIN, EV_MEMORY_END
    };

    enum Banter
    {
        B_NONE = 0,
        B_BELL_FIRST,          // Flick "Don't worry. I know exactly what I'm doing."
        B_BIRD,                // the tiny bird in the tower
        B_EYES,                // a pair of eyes in a window
        B_CHAIR_A, B_CHAIR_B,  // Pip and the chair
        B_PORTRAIT_FACE,       // Flick and the portrait
        B_FIREPLACE, B_MIRROR_HALL, B_CLOCK, B_WRONG_PORTRAIT, B_RIGHT_NEAR,
        B_BOOK_FOLLOW,         // Pip and the book that follows him
        B_BOOK_CHATTY,         // Tock and the book that opens and closes
        B_DUST, B_MOUSEHOLE, B_SHELF, B_CLUE_FOUND,
        B_PENDULUM, B_GEAR, B_MIRROR_TOWER, B_GEAR_JAM,
        B_LOCKED_DOOR,
        B_COUNT
    };

    struct Line { int who; const char* text; int ev; int evEnd; };

    const Line* scene(int id, int& n);
    const Line* banter(int id, int& n);
}

#endif
