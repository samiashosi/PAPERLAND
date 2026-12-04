// ============================================================
// village_story.h - Chapter 2 storybook text: narrator passages
// and character dialogue, shown as typewriter pages with portraits.
// Narrator lines are proposed additions; spoken dialogue is the
// approved wording from the design document.
// ============================================================
#ifndef VILLAGE_STORY_H
#define VILLAGE_STORY_H

namespace village_story
{
    enum Scene
    {
        S_ARRIVAL = 1,      // Scene 1: A Village Beyond the Forest
        S_CLOCK_INTRO,      // Scene 2: The Mystery of the Missing Clock
        S_OWL,              // Scene 3: A Warning from Professor Owl
        S_PAGE_A,           // Scene 4, Page A: the silent windmill
        S_PAGE_B,           // Scene 4, Page B: the quiet marketplace
        S_PAGE_C,           // Scene 4, Page C: the frozen fountain
        S_REPAIR_BEGIN,     // Scene 5: the clock tower's final secret
        S_ENDING            // Scene 6: the village comes alive again
    };

    void init();
    void start(int scene);
    void update(float dt);
    void draw();
    bool active();
    bool skippingIntro();               // SKIP STORY was pressed during the introduction
    bool panelHit(float x, float y);
    bool click(float x, float y);       // Next button / panel; true = consumed
    void advance();                     // Space / Enter: finish typing, then next line
    void skipScene();                   // SKIP STORY / S: end the page at once
    void restartScene();                // R
    int  takeFinished();                // scene number that just ended (once), else 0
    int  currentScene();
}

#endif
