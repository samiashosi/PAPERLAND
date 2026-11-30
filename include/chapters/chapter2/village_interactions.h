// ============================================================
// village_interactions.h - Chapter 2 HUD and interface pieces:
// title, "n / 3" gear counter, location label, toast, hover cursor,
// reward-gear flight, Back to Book button, completion panel.
// ============================================================
#ifndef VILLAGE_INTERACTIONS_H
#define VILLAGE_INTERACTIONS_H

#include <string>

namespace village_ui
{
    void init();
    void update(float dt);

    void toast(const std::string& title, const std::string& body, float seconds);
    void setHover(bool clickable);                  // hand cursor on clickable things
    void resetCursor();

    // reward: a gear rises from (x0,y0) and flies into the HUD counter
    void flyGear(int type, float x0, float y0);
    bool gearFlying();

    void drawHUD(const char* hoverLabel, bool paused);   // minimal: gear counter, toast, small hover tag

    // storybook page turn between scenes: midpoint fires once (switch the scene there)
    void startPageTurn();
    bool pageTurning();
    bool takePageTurnMid();
    void drawPageTurn();
    bool backButtonHit(float x, float y);
    void drawBackButton();

    // completion panel; t = seconds since it appeared
    void drawComplete(float t);
    int  completeClick(float x, float y);           // 1 = Return to Book, 2 = Replay, 0 = none
}

#endif
