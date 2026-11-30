// ============================================================
// chapter2.h - Chapter 2: The Paper Village
//              "The Mystery of the Missing Clock"
// ============================================================
#ifndef CHAPTER2_H
#define CHAPTER2_H

#include "core/chapter.h"

void startChapter2();
void updateChapter2();
void drawChapter2();
bool handleChapter2Mouse(float x, float y);
void handleChapter2MouseMove(float x, float y);
void handleChapter2Keyboard(unsigned char key);
void handleChapter2SpecialKey(int key);
bool isChapter2Complete();
bool chapter2BackButtonHit(float x, float y);
bool chapter2Escape();

const Chapter& chapter2();

#endif
