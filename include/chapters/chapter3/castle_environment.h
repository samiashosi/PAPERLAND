// ============================================================
// castle_environment.h - twilight sky, moon, clouds, mountains,
// pine forest, moat, foreground grass / rocks / flowers.
// ============================================================
#ifndef CASTLE_ENVIRONMENT_H
#define CASTLE_ENVIRONMENT_H

namespace castle_env
{
    void init();
    void update(float dt);

    void drawSky();
    void drawMoonAndClouds();
    void drawMountains();
    void drawForest();             // pines and bushes behind the castle
    void drawGround();             // far bank, moat, near bank and path
    void drawRocksAndChestCover(); // rocks that hide the treasure
    void drawForeground();         // grass, flowers, front pines
    void drawStageFrame();         // page border that masks the camera edges

    const char* hover(float x, float y);   // label of scenery under the mouse, or nullptr
    bool poke(float x, float y);           // react to a click
    float rockSlide();                     // 0..1 how far the rocks have moved aside
}

#endif
