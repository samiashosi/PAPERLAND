// ============================================================
// castle_story.h - the dialogue panel: typewriter text, portraits,
// events fired from lines, and non-blocking banter.
// ============================================================
#ifndef CASTLE_STORY_H
#define CASTLE_STORY_H

namespace castle_story
{
    void init();
    void start(int scene);          // blocking story scene (castle_dlg::Scene)
    void banter(int id);            // short optional exchange, never blocks the game
    void update(float dt);
    void draw();
    bool active();                  // a blocking scene is showing
    bool banterActive();
    bool panelHit(float x, float y);
    bool click(float x, float y);
    void advance();
    void skip();                                  // SKIP STORY / S: end the scene, keeping its events
    bool skipHit(float x, float y);
    int  takeFinished();            // scene that just ended (once), else 0
    int  takeEvent();               // pending line event (castle_dlg::Ev), else 0
    int  currentScene();
    int  lineIndex();
}

#endif
