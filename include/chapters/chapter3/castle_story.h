// ============================================================
// castle_story.h - Chapter 3 dialogue (Scenes 1-6 of the storyline)
// shown as typewriter pages with portraits.
// ============================================================
#ifndef CASTLE_STORY_H
#define CASTLE_STORY_H

namespace castle_story
{
    enum Scene
    {
        S_JOURNEY = 1,         // Scene 1: The Journey to the Castle
        S_ENTRANCE,            // Scene 2: The Mysterious Castle Entrance
        S_DRAGON,              // Scene 3: The Friendly Castle Dragon
        S_CHEST_FOUND,         // Scene 4 (before the click): the hidden chest
        S_CHEST_OPENED,        // Scene 4 (after the click)
        S_AWAKENING,           // Scene 5: the awakening of the castle
        S_PORTAL               // Scene 6: the magical portal
    };

    void init();
    void start(int scene);
    void update(float dt);
    void draw();
    bool active();
    bool panelHit(float x, float y);
    bool click(float x, float y);
    void advance();                // Space / Enter
    int  takeFinished();           // scene that just ended (once), else 0
    int  currentScene();
    int  lineIndex();              // which line of the current scene is showing
}

#endif
