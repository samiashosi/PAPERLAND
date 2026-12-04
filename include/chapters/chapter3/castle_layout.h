// ============================================================
// castle_layout.h - where everything stands (logical 1000 x 650 space)
// plus the list of clickable objects shared by all rooms.
// ============================================================
#ifndef CASTLE_LAYOUT_H
#define CASTLE_LAYOUT_H

namespace castle
{
    // visible stage (same page frame as the other chapters)
    const float L = 62.0f, R = 938.0f, B = 100.0f, T = 586.0f;

    // ---- exterior ----
    const float CX = 500.0f;
    const float WALL_Y = 236.0f;
    const float BANK_Y = 172.0f;
    const float MOAT_Y1 = 172.0f, MOAT_Y2 = 236.0f;
    const float GATE_X1 = 466.0f, GATE_X2 = 534.0f, GATE_TOP = 318.0f;
    const float FRONT_TOWER_X[2] = { 345.0f, 655.0f };
    const float FRONT_TOWER_TOP = 414.0f, FRONT_TOWER_W = 80.0f;
    const float BACK_TOWER_X[2] = { 436.0f, 564.0f };
    const float FAR_TOWER_X[2] = { 232.0f, 768.0f };
    const float KEEP_X1 = 410.0f, KEEP_X2 = 590.0f, KEEP_TOP = 372.0f;
    const float SPIRE_TOP = 468.0f;
    const float BRIDGE_HINGE_Y = 236.0f, BRIDGE_LOW_Y = 168.0f;
    const float BELL_X = 598.0f, BELL_Y = 238.0f;          // the castle bell on its post by the moat
    const float HERO_Y = 124.0f;

    const int WINDOW_COUNT = 16;
    void windowPos(int i, float& x, float& y, float& w, float& h);
    const int FLAG_COUNT = 5;
    void flagPos(int i, float& x, float& y);
    float unfoldStage(float unfold, float start, float end);

    // ---- interiors ----
    const float FLOOR_TOP = 200.0f;          // where the wall meets the floor
    const float ROOM_HERO_Y = 128.0f;

    // tower mechanism puzzle
    const float LANTERN_X = 140.0f, LANTERN_Y = 400.0f;
    const float MIRROR_X[2] = { 300.0f, 300.0f }, MIRROR_Y[2] = { 400.0f, 505.0f };
    const float MECH_X = 625.0f, MECH_Y = 505.0f;
    const float GEAR_X[3] = { 255.0f, 345.0f, 438.0f }, GEAR_Y[3] = { 262.0f, 278.0f, 258.0f }, GEAR_R[3] = { 44.0f, 34.0f, 46.0f };
    const float PEND_X = 790.0f, PEND_Y = 570.0f, PEND_LEN = 200.0f;

    // everything that can be clicked, in every room
    enum Obj
    {
        O_NONE = 0,
        // exterior
        O_BELL, O_BRIDGE, O_GATE, O_WINDOW, O_DRAGON, O_CASTLE,
        // hall
        O_H_BIRD, O_H_MOON, O_H_FLOWER, O_H_RIDDLE, O_H_CHAIR, O_H_FIRE, O_H_MIRROR, O_H_CLOCK,
        O_H_CHANDELIER, O_H_DOOR_BACK, O_H_DOOR_FWD, O_H_LORD, O_H_LADY,
        // library
        O_L_CLUE0, O_L_CLUE1, O_L_CLUE2, O_L_TABLE, O_L_DUSTY, O_L_MOUSE, O_L_CHATTY, O_L_SHELF,
        O_L_FOLLOW, O_L_DOOR_BACK, O_L_STAIRS,
        // tower
        O_T_GEAR0, O_T_GEAR1, O_T_GEAR2, O_T_MIRROR0, O_T_MIRROR1, O_T_PENDULUM, O_T_MECH,
        O_T_DOOR_BACK, O_T_DOOR_FWD, O_T_STAIRS, O_T_FURNITURE,
        // terrace
        O_F_SYM0, O_F_SYM1, O_F_SYM2, O_F_PAGE,
        // heroes
        O_HERO0, O_HERO1, O_HERO2
    };
}

#endif
