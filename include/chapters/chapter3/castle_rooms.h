// ============================================================
// castle_rooms.h - the interior environments: Hall of Impossible
// Things, Library of Lost Memories and the Upside-Down Tower, with
// every hidden interaction.  (The exterior lives in castle_environment
// and castle_objects.)
// ============================================================
#ifndef CASTLE_ROOMS_H
#define CASTLE_ROOMS_H

namespace castle_rooms
{
    void init();
    void update(float dt);

    void drawHall(bool restored);          // restored: portraits smile, chandelier calm (shown while the castle transforms)
    void drawLibrary(bool restored);       // restored: books settled on their shelves
    void drawTower();                      // drawn inside beginFlip()/endFlip()
    void drawMemory(float t);              // the dragon's memory (cinematic)
    void drawFragments(int room);          // story fragments waiting to be collected

    int  hit(int room, float x, float y);  // castle::Obj under the point
    const char* label(int obj);
    int  poke(int obj);                    // plays the object's reaction, returns a castle_dlg::Banter id (or 0)

    // scripted moments
    void wakePortrait();                   // the riddle portrait opens its eyes
    void chairFlee(float fromX);           // the chair slides away from Pip
    void bookHitsFlick(float x, float y);  // a floating book bonks Flick
    void showFragment(int i, bool on);
    void fragmentPos(int i, float& x, float& y);
    void setGravity(float flipDeg);        // 180 = upside down
    float gravity();
    void beginFlip();
    void endFlip();
    void bookFollow(int hero);             // floating book follows a hero (-1 none)
    void clueOpen(int i);                  // clue book flashes open
    void setRiddleExpression(int e);       // 0 neutral 1 surprised 2 angry 3 smile
    void symbolPos(int i, float& x, float& y);   // the three symbols on the terrace
    void pagePos(float& x, float& y);
    float libBookX(int i);
    float libBookY(int i);
}

#endif
