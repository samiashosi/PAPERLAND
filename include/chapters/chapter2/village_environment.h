// ============================================================
// village_environment.h - Chapter 2 scenery: sky, hills, ground,
// river, bridge, paths, trees, foreground decoration.
// Everything here is decorative (nothing clickable).
// ============================================================
#ifndef VILLAGE_ENVIRONMENT_H
#define VILLAGE_ENVIRONMENT_H

namespace village_env
{
    void init();
    void update(float dt);

    // draw order, far to near (chapter2.cpp interleaves objects/characters)
    void drawBackground();          // sky, sun, clouds, hills, rooftops, ground
    void drawRiverAndPaths();       // river, cobbled paths
    void drawBridge();
    void drawTreesBehind();         // trees and bushes behind the buildings
    void drawForeground();          // fences, lamps, barrels, bench, signpost, flower beds
    void drawStageFrame();          // paper border

    float riverX(float y);          // centre of the river at height y (for layout / bridge)
    float riverWidth(float y);
    // click reactions: flowers, trees, bushes, clouds, sun, lamps, signpost, river, grass
    const char* hover(float x, float y);   // label of what is under the mouse, or nullptr
    bool poke(float x, float y);           // react; true if something was hit

    float groundTop();              // for scenery height maths
}

#endif
