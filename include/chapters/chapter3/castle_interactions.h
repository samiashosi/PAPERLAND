// ============================================================
// castle_interactions.h - HUD pieces: hover tag, hint pill, toast,
// "?" hint button, fragment counter, room title, Back to Book and
// the ending card.  (Hit testing lives in castle_rooms / castle_obj.)
// ============================================================
#ifndef CASTLE_INTERACTIONS_H
#define CASTLE_INTERACTIONS_H

#include <string>

namespace castle_ui
{
    void init();
    void update(float dt);

    void setHover(bool clickable);
    void resetCursor();
    void toast(const std::string& text, float seconds);

    void drawHUD(const char* hoverLabel, const char* hint, bool paused);
    void drawBackButton();
    bool backButtonHit(float x, float y);

    bool hintButtonHit(float x, float y);
    void drawHintButton(bool glowing);
    void slotPos(int i, float& x, float& y);                 // where collected fragments land
    void drawFragmentCounter(const bool got[3], float flash);
    void drawRoomTitle(const char* title);
    void drawEnding(float fade, float card);                 // cream fade + "PAPERLAND - The End... or is it?"
}

#endif
