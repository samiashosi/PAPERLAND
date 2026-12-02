// ============================================================
// castle_objects.h - the castle itself, drawbridge, flags, windows
// and the treasure chest.
// ============================================================
#ifndef CASTLE_OBJECTS_H
#define CASTLE_OBJECTS_H

namespace castle_obj
{
    void init();
    void update(float dt);

    void drawCastle();             // walls, towers, keep, roofs, flags, windows (unfolds in order)
    void drawBridge();             // gate cover / drawbridge with chains
    void drawChest();

    bool bridgeHit(float x, float y);
    bool chestHit(float x, float y);
    bool castleHit(float x, float y);
    void bridgePoke();
    void chestPoke();
    void flagFlutter(float amount);
    float chestTopX();
    float chestTopY();
}

#endif
