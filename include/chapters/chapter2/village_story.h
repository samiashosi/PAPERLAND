// ============================================================
// village_story.h - the approved Chapter 2 dialogue (design doc,
// Scenes 1-4), typewriter text, portraits, Next button.
// ============================================================
#ifndef VILLAGE_STORY_H
#define VILLAGE_STORY_H

namespace village_story
{
    enum Scene
    {
        S_ARRIVAL = 1,      // Scene 1: Flick, Pip, Tock
        S_CLOCK_INTRO,      // Scene 2: Flick, Tock, Pip, Professor Owl
        S_GOLD_FOUND,       // Scene 3: Tock, Pip, Flick
        S_REPAIR_BEGIN,     // Scene 4, first line (Professor Owl)
        S_REPAIR_END        // Scene 4, remaining lines after the clock restarts
    };

    void init();
    void start(int scene);
    void update(float dt);
    void draw();
    bool active();
    bool click(float x, float y);       // Next button; true = click consumed
    void advance();                     // Space / Enter: finish typing, then next line
    void restartScene();                // R
    int  takeFinished();                // scene number that just ended (once), else 0
    int  currentScene();
}

#endif
