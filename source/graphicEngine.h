#ifndef GRAPHIC_ENGINE_H
#define GRAPHIC_ENGINE_H

void delayFrames(int frames);
int getTileIndex(char c);
void drawTextWrap(u16* map, int x, int y, int maxWidth, const char* text, int pal);
void drawText(u16* map, int x, int y, const char* text, int pal);
void drawWindow(u16* map, int x, int y, int w, int h, int pal);
void drawIcon16(u16* map, int x, int y, int baseTile, int pal);
void clearTextLayer(u16* map);
void initializeVideoSystem();
void drawPage(u16* map);
void animatePageSlide(u16* map);
void drawListBlock();
void drawRedditLogo64x64(u16* map, int x, int y);
void drawSearchButton(int x, int y);

#endif