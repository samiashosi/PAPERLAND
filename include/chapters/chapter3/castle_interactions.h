// ============================================================
// castle_interactions.h - mouse hit detection, hint text, HUD pieces
// (hover tag, hint pill, toast, Back to Book) and the ending cards.
// ============================================================
#ifndef CASTLE_INTERACTIONS_H
#define CASTLE_INTERACTIONS_H

#include <string>

namespace castle_ui
{
    enum Target { T_NONE, T_BRIDGE, T_DRAGON, T_CHEST, T_PORTAL, T_HERO, T_CASTLE };

    void init();
    void update(float dt);

    Target hitTest(float x, float y, int* heroId);   // what is under the mouse right now
    const char* targetLabel(Target t, int heroId);

    void setHover(bool clickable);
    void resetCursor();
    void toast(const std::string& text, float seconds);

    void drawHUD(const char* hoverLabel, const char* hint, bool paused);
    void drawBackButton();
    bool backButtonHit(float x, float y);
    void drawEnding(float fade, float card);         // white fade + "PAPERLAND - THE END"
}

#endif
