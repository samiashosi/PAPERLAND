// ============================================================
// castle_finale.h - the last page of PAPERLAND: the whole cast
// celebrates together on a storybook page.  Click the characters to
// make them jump and cheer, CHEER! makes everybody cheer, and
// CLOSE THE BOOK ends the story.
// ============================================================
#ifndef CASTLE_FINALE_H
#define CASTLE_FINALE_H

namespace castle_end
{
    enum Click { CK_NONE = 0, CK_CONSUMED, CK_CLOSE };

    void begin();
    void update(float dt, float pageAlpha);
    void draw(float pageAlpha);
    int  click(float x, float y, float pageAlpha);       // CK_CLOSE = close the book
    const char* hover(float x, float y, float pageAlpha); // hover label (or 0); also tells whether it is clickable
    void cheerAll();
    bool overButton(float x, float y);
}

#endif
