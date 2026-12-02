// ============================================================
// castle_layout.h - where everything stands (logical 1000 x 650 space).
// ============================================================
#ifndef CASTLE_LAYOUT_H
#define CASTLE_LAYOUT_H

namespace castle
{
    // visible stage (same page frame as the other chapters)
    const float L = 62.0f, R = 938.0f, B = 100.0f, T = 586.0f;

    const float CX = 500.0f;                 // castle centre line
    const float WALL_Y = 236.0f;             // foot of the castle walls
    const float BANK_Y = 172.0f;             // near bank of the moat (top of the foreground grass)
    const float MOAT_Y1 = 172.0f, MOAT_Y2 = 236.0f;

    // castle parts
    const float GATE_X1 = 466.0f, GATE_X2 = 534.0f, GATE_TOP = 318.0f;
    const float FRONT_TOWER_X[2] = { 345.0f, 655.0f };
    const float FRONT_TOWER_TOP = 414.0f, FRONT_TOWER_W = 80.0f;
    const float BACK_TOWER_X[2] = { 436.0f, 564.0f };
    const float FAR_TOWER_X[2] = { 232.0f, 768.0f };
    const float KEEP_X1 = 410.0f, KEEP_X2 = 590.0f, KEEP_TOP = 372.0f;
    const float SPIRE_TOP = 468.0f;          // central tower

    // bridge hinge (foot of the gate) and free end when lowered
    const float BRIDGE_HINGE_Y = 236.0f, BRIDGE_LOW_Y = 168.0f;

    // hero ground line
    const float HERO_Y = 124.0f;

    // hidden treasure beside the castle
    const float CHEST_X = 836.0f, CHEST_Y = 132.0f;

    // magical portal (left hill)
    const float PORTAL_X = 160.0f, PORTAL_Y = 300.0f, PORTAL_R = 66.0f;

    // windows (they light up one by one)
    const int WINDOW_COUNT = 16;
    void windowPos(int i, float& x, float& y, float& w, float& h);

    // flags on the towers
    const int FLAG_COUNT = 5;
    void flagPos(int i, float& x, float& y);

    // pop-up window helper: progress of an element inside the unfolding sequence
    float unfoldStage(float unfold, float start, float end);
}

#endif
