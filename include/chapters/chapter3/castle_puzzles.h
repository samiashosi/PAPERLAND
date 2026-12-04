// ============================================================
// castle_puzzles.h - the three puzzles with three different mechanics
// (logic: portraits, sequence: story pages, mechanics: gears + mirrors
// + pendulum) and the final symbol sequence.
// ============================================================
#ifndef CASTLE_PUZZLES_H
#define CASTLE_PUZZLES_H

namespace castle_pz
{
    enum Event { PZ_NONE = 0, PZ_P1_SOLVED, PZ_P2_SOLVED, PZ_P2_WRONG, PZ_P3_SOLVED, PZ_P3_CHARGED, PZ_P3_GEARS, PZ_SYMBOLS_DONE };

    void init();
    void update(float dt);
    int  takeEvent();
    const char* hint(int puzzle);                // 1, 2, 3 or 4 (final); escalates on every call

    // ---- Puzzle 1: the portrait's riddle (logic and observation) ----
    void p1Activate(bool on);
    bool p1Active();
    int  p1Choose(int idx);                      // 0 bird, 1 moon, 2 flower: -1 inactive, 0 wrong, 1 correct
    float p1Shake(int idx);
    float p1Rotate();                            // degrees the flower portrait's frame has spun
    float p1Open();                              // how far the hidden compartment has opened
    bool p1Solved();
    int  p1Wrong();

    // ---- Puzzle 2: reconstruct the forgotten story (sequence and memory) ----
    void p2Clue(int i);
    bool p2ClueFound(int i);
    const char* p2ClueText(int i);
    void p2Open();
    void p2Close();
    bool p2IsOpen();
    bool p2Click(float x, float y);
    void p2Draw();
    bool p2Solved();
    float p2BookGlow();

    // ---- Puzzle 3: the tower mechanism (mechanical and spatial reasoning) ----
    enum P3Step { P3_GEARS, P3_MIRRORS, P3_PENDULUM, P3_MECH, P3_DONE };
    int  p3Step();
    int  p3Gear(int i);                          // 1 turned, 0 locked already, -1 jammed
    int  p3Mirror(int i);                        // 1 turned, -1 not yet
    int  p3Pendulum();                           // 2 poked (faster), 1 stopped, 0 missed, -1 not yet
    int  p3Mech();                               // 1 activated, -1 not ready
    float p3GearAngle(int i);
    bool p3GearAligned(int i);
    float p3GearTarget(int i);                   // degrees of the golden mark
    int  p3MirrorState(int i);
    float p3MirrorWave(int i);
    float p3Gears();                             // 0..1 how many gears are locked
    bool p3BeamOn();
    int  p3Beam(float* xy);                      // fills a polyline, returns point count
    bool p3BeamHitsMech();
    float p3PendulumAngle();
    bool p3PendulumLocked();
    float p3ZoneAngle();
    float p3ZoneHalf();
    float p3MechGlow();
    float p3Door();                              // hidden door behind the pendulum 0..1
    float p3Tilt();                              // the tower leans until the mechanism is solved
    float p3GearKick(int i);
    void drawStepsHud();

    // ---- final: Courage, Friendship, Wisdom ----
    void symShow(bool on);
    float symVisible();
    int  symClick(int i);                        // 1 correct, 0 wrong order, -1 hidden/done
    bool symLit(int i);
    int  symNext();
    int  symCount();
    float symWrong(int i);
}

#endif
