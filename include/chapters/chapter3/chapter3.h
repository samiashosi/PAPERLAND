// ============================================================
// chapter3.h - Chapter 3: The Magical Castle
//              "The Secret Behind the Castle"
// ============================================================
#ifndef CHAPTER3_H
#define CHAPTER3_H

#include "core/chapter.h"

void startChapter3();
void updateChapter3();
void drawChapter3();
bool handleChapter3Mouse(float x, float y);
void handleChapter3MouseMove(float x, float y);
void handleChapter3Keyboard(unsigned char key);
void handleChapter3SpecialKey(int key);
bool isChapter3Complete();
bool chapter3BackButtonHit(float x, float y);
bool chapter3Escape();

const Chapter& chapter3();

#endif
