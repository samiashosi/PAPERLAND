// ============================================================
// village_puzzles.h - the four Chapter 2 puzzles (overlay mini-games):
//   windmill blade alignment  -> Golden Gear
//   marketplace fruit order   -> Silver Gear
//   fountain water channels   -> Crystal Gear
//   clock mechanism           -> place all three gears
// Each puzzle is independent, can be closed unfinished, retried,
// and reports success once through takeSolved().
// ============================================================
#ifndef VILLAGE_PUZZLES_H
#define VILLAGE_PUZZLES_H

#include "chapters/chapter2/village_state.h"

namespace village_pz
{
    void init();                            // forget everything (chapter start)
    bool open(village::PuzzleId id);        // false if already solved / not allowed
    void close();                           // closes unfinished; progress of the clock is kept
    bool isOpen();
    village::PuzzleId current();

    void update(float dt);
    void draw();                            // dim + panel + puzzle (nothing when closed)
    bool click(float x, float y);           // true = consumed (the overlay swallows every click)
    void mouseMove(float x, float y);
    void restart();                         // R: replay the open puzzle from scratch

    int  takeSolved();                      // PuzzleId that was just solved (once), else -1
    int  testMarketSlot(int step);          // test hook: shelf slot (0..3) for order step 0..3
    float rewardX();                        // where the reward gear appears (puzzle centre)
    float rewardY();
}

#endif
