#include <nds.h>
#include <dswifi9.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <nds/ndstypes.h>
#include <nds/arm9/background.h>
#include <time.h>

#include <stdio.h>
#include <string.h>

#include <font8x8.h>
#include <blocks-tile.h>
#include <icons.h>

#include "definitions.h"

#include "graphicEngine.h"

int tileBaseFont;
int tileBaseBlocks;
int tileBaseIcons;

extern u16* mapTop;
extern u16* mapBottom;

extern char titles[MAX_POSTS][64];
extern char authors[MAX_POSTS][64];
extern int currentPage;
extern int totalPosts;

void delayFrames(int frames) {
    for (int i = 0; i < frames; i++) {
        swiWaitForVBlank();
    }
}

int getTileIndex(char c) {
    if (c >= 32 && c <= 126) {
        return c - 32; 
    }
    return 0; 
}

void drawTextWrap(u16* map, int x, int y, int maxWidth, const char* text, int pal) {
    int curX = x;
    int curY = y;

    while (*text) {
        if (*text == '\n') {
            curY++;
            curX = x;
            text++;
            continue;
        }

        if (*text == ' ') {
            if (curX < x + maxWidth) curX++;
            text++;
            continue;
        }

        const char* wordStart = text;
        int wordLen = 0;

        while (text[wordLen] && text[wordLen] != ' ' && text[wordLen] != '\n') {
            wordLen++;
        }

        if (wordLen > maxWidth) {

            for (int i = 0; i < wordLen; i++) {

                if (curX >= x + maxWidth) {
                    curY++;
                    curX = x;
                }

                if (curX < 32 && curY < 32) {
                    map[curY * 32 + curX] = getTileIndex(wordStart[i]) | (pal << 12);
                }

                curX++;
            }

            text += wordLen;
            continue;
        }

        if (curX + wordLen > x + maxWidth) {
            curY += 2;
            curX = x;
        }

        for (int i = 0; i < wordLen; i++) {
            if (curX < 32 && curY < 32) {
                map[curY * 32 + curX] = getTileIndex(wordStart[i]) | (pal << 12);
            }
            curX++;
        }

        text += wordLen;

        if (*text == ' ') {
            if (curX < x + maxWidth) curX++;
            text++;
        }
    }
}


void drawText(u16* map, int x, int y, const char* text, int pal) {
    int curX = x;
    int curY = y;

    while (*text) {
        if (*text == '\n') {
            curY++;
            curX = x;
        } else {
            if (curX < 32 && curY < 32) {
                map[curY * 32 + curX] = getTileIndex(*text) | (pal << 12);
            }
            curX++;
        }
        text++;
    }
}

void drawWindow(u16* map, int x, int y, int w, int h, int pal) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {

            int px = x + i;
            int py = y + j;

            if (px < 0 || px >= 32 || py < 0 || py >= 32)
                continue;

            int tile;

            if (i == 0 && j == 0) tile = TILE_TL;
            else if (i == w-1 && j == 0) tile = TILE_TR;
            else if (i == 0 && j == h-1) tile = TILE_BL;
            else if (i == w-1 && j == h-1) tile = TILE_BR;
            else if (j == 0) tile = TILE_T;
            else if (j == h-1) tile = TILE_B;
            else if (i == 0) tile = TILE_L;
            else if (i == w-1) tile = TILE_R;
            else tile = TILE_C;

            map[py * 32 + px] = tile | (pal << 12);
        }
    }
}

void drawIcon16(u16* map, int x, int y, int baseTile, int pal) {
    u16 attr = (pal << 12);

    int row1 = y * 32;
    int row2 = (y + 1) * 32;

    map[row1 + x]     = baseTile     | attr;
    map[row1 + x + 1] = baseTile + 1 | attr;
    map[row2 + x]     = baseTile + 2 | attr;
    map[row2 + x + 1] = baseTile + 3 | attr;
}

void clearTextLayer(u16* map) {
    memset(map, 0, 32 * 32 * 2);
}

void initializeVideoSystem(){
    videoSetMode(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    int bgTop = bgInit(0, BgType_Text4bpp, BgSize_T_256x256, 0, 1);
    mapTop = bgGetMapPtr(bgTop);

    dmaCopy(font8x8Tiles, bgGetGfxPtr(bgTop), sizeof(font8x8Tiles));

    videoSetModeSub(MODE_0_2D);
    vramSetBankC(VRAM_C_SUB_BG);

    int bgBottom = bgInitSub(0, BgType_Text4bpp, BgSize_T_256x256, 0, 1);
    mapBottom = bgGetMapPtr(bgBottom);

    dmaCopy(font8x8Tiles, bgGetGfxPtr(bgBottom), sizeof(font8x8Tiles));

    int blockOffset = sizeof(font8x8Tiles) / 32;
    
    u16* gfxTop = bgGetGfxPtr(bgTop);
    u16* gfxBottom = bgGetGfxPtr(bgBottom);

    tileBaseFont = 0;
    dmaCopy(font8x8Tiles,
        gfxTop + tileBaseFont * 16,
        sizeof(font8x8Tiles));

    tileBaseBlocks = tileBaseFont + (sizeof(font8x8Tiles) / 32);
    dmaCopy(blocks_tileTiles,
            gfxTop + tileBaseBlocks * 16,
            sizeof(blocks_tileTiles));

    dmaCopy(blocks_tileTiles,
        gfxBottom + tileBaseBlocks * 16,
        sizeof(blocks_tileTiles));

    tileBaseIcons = tileBaseBlocks + (sizeof(blocks_tileTiles) / 32);
    dmaCopy(iconsTiles,
        gfxTop + tileBaseIcons * 16,
        sizeof(iconsTiles));

    for (int i = 0; i < 16; i++) {
        BG_PALETTE[1 * 16 + i] = blocks_tilePal[i];
        BG_PALETTE_SUB[1 * 16 + i] = blocks_tilePal[i];
    }
    int iconOffset = blockOffset + sizeof(blocks_tileTiles) / 32;

    for(int i = 0; i < 16; i++) {
        BG_PALETTE[2 * 16 + i] = iconsPal[i];
        BG_PALETTE_SUB[2 * 16 + i] = iconsPal[i];
    }

    dmaCopy(iconsTiles,
            gfxBottom + iconOffset * 16,
            sizeof(iconsTiles));

    clearTextLayer(mapTop);
    clearTextLayer(mapBottom);

    BG_PALETTE[0 * 16 + 0] = RGB15(0,0,0);       
    BG_PALETTE[0 * 16 + 1] = RGB15(31,28,26);    


    BG_PALETTE[3 * 16 + 0] = RGB15(0,0,0);
    BG_PALETTE[3 * 16 + 1] = RGB15(0,0,31);
    
    BG_PALETTE_SUB[0 * 16 + 0] = RGB15(0,0,0);
    BG_PALETTE_SUB[0 * 16 + 1] = RGB15(31,28,26);


    BG_PALETTE_SUB[5 * 16 + 0] = RGB15(0,0,0);
    BG_PALETTE_SUB[5 * 16 + 1] = RGB15(31,12,0);

    for (int i = 0; i < 16; i++) {
        BG_PALETTE_SUB[1 * 16 + i] = blocks_tilePal[i];
    }
}

void drawPage(u16* map) {
    clearTextLayer(map);

    int start = currentPage * 3;
    int y = 2;

    for (int i = 0; i < 3; i++) {
        int index = start + i;
        if (index >= totalPosts) break;

        drawWindow(map, 1, y, 30, 5, 1);

        drawText(map, 2, y+1, titles[index], 0);
        drawText(map, 2, y+3, authors[index], 0);

        y += 6;
    }

    drawIcon16(mapBottom, 0, 22, ICON_BACK, 2);
    drawIcon16(mapBottom, 30, 22, ICON_NEXT, 2);
}

void animatePageSlide(u16* map) {
    int start = currentPage * 3;

    int targetX = 1;

    for (int frame = 32; frame > 1; frame--) {

        clearTextLayer(map);

        for (int i = 0; i < 3; i++) {
            int index = start + i;
            if (index >= totalPosts) break;

            int delay = i * 5;
            int x = frame + delay;

            int y = 2 + i * 6;

            drawWindow(map, x, y, 30, 5, 1);
            drawText(map, x+1, y+1, titles[index], 0);
            drawText(map, x+1, y+3, authors[index], 0);
        }

        drawIcon16(mapBottom, 0, 22, ICON_BACK, 2);
        drawIcon16(mapBottom, 30, 22, ICON_NEXT, 2);

        swiWaitForVBlank();
    }

    for (int fix = 0; fix < 6; fix++) {

        clearTextLayer(map);

        for (int i = 0; i < 3; i++) {
            int index = start + i;
            if (index >= totalPosts) break;

            int x = targetX;

            int y = 2 + i * 6;

            drawWindow(map, x, y, 30, 5, 1);
            drawText(map, x+1, y+1, titles[index], 0);
            drawText(map, x+1, y+3, authors[index], 0);
        }

        drawIcon16(mapBottom, 0, 22, ICON_BACK, 2);
        drawIcon16(mapBottom, 30, 22, ICON_NEXT, 2);

        swiWaitForVBlank();
    }

    drawPage(map); 
}

void drawSearchButton(int x, int y){
    //TOPO:
    drawIcon16(mapBottom, x, y, ICON_BIG_BLOCK_TL, 2);
    drawIcon16(mapBottom, x+2, y, ICON_BIG_BLOCK_T, 2);
    drawIcon16(mapBottom, x+4, y, ICON_BIG_BLOCK_T, 2);
    drawIcon16(mapBottom, x+6, y, ICON_BIG_BLOCK_T, 2);
    drawIcon16(mapBottom, x+8, y, ICON_BIG_BLOCK_T, 2);
    drawIcon16(mapBottom, x+10, y, ICON_BIG_BLOCK_TR, 2);

    //ESQUERDA:
    drawIcon16(mapBottom, x, y+2, ICON_BIG_BLOCK_L, 2);
    drawIcon16(mapBottom, x, y+4, ICON_BIG_BLOCK_L, 2);
    drawIcon16(mapBottom, x, y+6, ICON_BIG_BLOCK_L, 2);

    //Baixo:
    drawIcon16(mapBottom, x, y+8, ICON_BIG_BLOCK_BL, 2);
    drawIcon16(mapBottom, x+2, y+8, ICON_BIG_BLOCK_B, 2);
    drawIcon16(mapBottom, x+4, y+8, ICON_BIG_BLOCK_B, 2);
    drawIcon16(mapBottom, x+6, y+8, ICON_BIG_BLOCK_B, 2);
    drawIcon16(mapBottom, x+8, y+8, ICON_BIG_BLOCK_B, 2);
    drawIcon16(mapBottom, x+10, y+8, ICON_BIG_BLOCK_BR, 2);

    //Direita:D
    drawIcon16(mapBottom, x+10, y+2, ICON_BIG_BLOCK_R, 2);
    drawIcon16(mapBottom, x+10, y+4, ICON_BIG_BLOCK_R, 2);
    drawIcon16(mapBottom, x+10, y+6, ICON_BIG_BLOCK_R, 2);

    //Preenchimento:
    drawIcon16(mapBottom, x+2, y+2, ICON_BIG_BLOCK_EMPTY, 2);
    drawIcon16(mapBottom, x+4, y+2, SEARCH_BUTTON_PART_1, 2);
    drawIcon16(mapBottom, x+6, y+2, SEARCH_BUTTON_PART_2, 2);
    drawIcon16(mapBottom, x+8, y+2, ICON_BIG_BLOCK_EMPTY, 2);
    
    drawIcon16(mapBottom, x+2, y+4, ICON_BIG_BLOCK_EMPTY, 2);
    drawIcon16(mapBottom, x+4, y+4, SEARCH_BUTTON_PART_3, 2);
    drawIcon16(mapBottom, x+6, y+4, SEARCH_BUTTON_PART_4, 2);
    drawIcon16(mapBottom, x+8, y+4, ICON_BIG_BLOCK_EMPTY, 2);
    
    drawIcon16(mapBottom, x+2, y+6, ICON_BIG_BLOCK_EMPTY, 2);
    drawIcon16(mapBottom, x+4, y+6, ICON_BIG_BLOCK_EMPTY, 2);
    drawIcon16(mapBottom, x+6, y+6, ICON_BIG_BLOCK_EMPTY, 2);
    drawIcon16(mapBottom, x+8, y+6, ICON_BIG_BLOCK_EMPTY, 2);

    drawText(mapBottom, x+3, y+7, "Not Yet", 5);   
}

void drawListBlock() {
        //Bloco Lista:
        //Topo:
        drawIcon16(mapBottom, 4, 4, ICON_BIG_BLOCK_TL, 2);
        drawIcon16(mapBottom, 6, 4, ICON_BIG_BLOCK_T, 2);
        drawIcon16(mapBottom, 8, 4, ICON_BIG_BLOCK_T, 2);
        drawIcon16(mapBottom, 10, 4, ICON_BIG_BLOCK_T, 2);
        drawIcon16(mapBottom, 12, 4, ICON_BIG_BLOCK_TR, 2);
        //Esquerda:
        drawIcon16(mapBottom, 4, 6, ICON_BIG_BLOCK_L, 2);
        drawIcon16(mapBottom, 4, 8, ICON_BIG_BLOCK_L, 2);
        drawIcon16(mapBottom, 4, 10, ICON_BIG_BLOCK_L, 2);
        drawIcon16(mapBottom, 4, 12, ICON_BIG_BLOCK_L, 2);
        drawIcon16(mapBottom, 4, 14, ICON_BIG_BLOCK_L, 2);
        drawIcon16(mapBottom, 4, 16, ICON_BIG_BLOCK_L, 2);
        //Embaixo:
        drawIcon16(mapBottom, 4, 18, ICON_BIG_BLOCK_BL, 2);
        drawIcon16(mapBottom, 6, 18, ICON_BIG_BLOCK_B, 2);
        drawIcon16(mapBottom, 8, 18, ICON_BIG_BLOCK_B, 2);
        drawIcon16(mapBottom, 10, 18, ICON_BIG_BLOCK_B, 2);
        drawIcon16(mapBottom, 12, 18, ICON_BIG_BLOCK_BR, 2);
        //Direita:
        drawIcon16(mapBottom, 12, 6, ICON_BIG_BLOCK_R, 2);
        drawIcon16(mapBottom, 12, 8, ICON_BIG_BLOCK_R, 2);
        drawIcon16(mapBottom, 12, 10, ICON_BIG_BLOCK_R, 2);
        drawIcon16(mapBottom, 12, 12, ICON_BIG_BLOCK_R, 2);
        drawIcon16(mapBottom, 12, 14, ICON_BIG_BLOCK_R, 2);
        drawIcon16(mapBottom, 12, 16, ICON_BIG_BLOCK_R, 2);
        //Prenximento:
        drawIcon16(mapBottom, 6, 6, ICON_BIG_BLOCK_BAR_START, 2);
        drawIcon16(mapBottom, 8, 6, ICON_BIG_BLOCK_BAR_MIDDLE, 2);
        drawIcon16(mapBottom, 10, 6, ICON_BIG_BLOCK_BAR_END, 2);

        drawIcon16(mapBottom, 6, 8, ICON_BIG_BLOCK_BAR_START, 2);
        drawIcon16(mapBottom, 8, 8, ICON_BIG_BLOCK_BAR_MIDDLE, 2);
        drawIcon16(mapBottom, 10, 8, ICON_BIG_BLOCK_BAR_END, 2);

        drawIcon16(mapBottom, 6, 10, ICON_BIG_BLOCK_BAR_START, 2);
        drawIcon16(mapBottom, 8, 10, ICON_BIG_BLOCK_BAR_MIDDLE, 2);
        drawIcon16(mapBottom, 10, 10, ICON_BIG_BLOCK_BAR_END, 2);

        drawIcon16(mapBottom, 6, 12, ICON_BIG_BLOCK_EMPTY, 2);
        drawIcon16(mapBottom, 8, 12, ICON_BIG_BLOCK_EMPTY, 2);
        drawIcon16(mapBottom, 10, 12, ICON_BIG_BLOCK_EMPTY, 2);

        drawIcon16(mapBottom, 6, 14, ICON_BIG_BLOCK_EMPTY, 2);
        drawIcon16(mapBottom, 8, 14, ICON_BIG_BLOCK_EMPTY, 2);
        drawIcon16(mapBottom, 10, 14, ICON_BIG_BLOCK_EMPTY, 2);

        drawIcon16(mapBottom, 6, 16, ICON_BIG_BLOCK_EMPTY, 2);
        drawIcon16(mapBottom, 8, 16, ICON_BIG_BLOCK_EMPTY, 2);
        drawIcon16(mapBottom, 10, 16, ICON_BIG_BLOCK_EMPTY, 2);

        drawText(mapBottom, 6, 14, "Recom-", 5);
        drawText(mapBottom, 6, 15, "mended", 5);
}

void drawRedditLogo64x64(u16* map, int x, int y) {
    drawIcon16(map, x, y, REDDIT_LOGO_PART_1, 2);
    drawIcon16(map, x+2, y, REDDIT_LOGO_PART_2, 2);
    drawIcon16(map, x+4, y, REDDIT_LOGO_PART_3, 2);
    drawIcon16(map, x+6, y, REDDIT_LOGO_PART_4, 2);
    drawIcon16(map, x, y+2, REDDIT_LOGO_PART_5, 2);
    drawIcon16(map, x+2, y+2, REDDIT_LOGO_PART_6, 2);
    drawIcon16(map, x+4, y+2, REDDIT_LOGO_PART_7, 2);
    drawIcon16(map, x+6, y+2, REDDIT_LOGO_PART_8, 2);
    drawIcon16(map, x, y+4, REDDIT_LOGO_PART_9, 2);
    drawIcon16(map, x+2, y+4, REDDIT_LOGO_PART_10, 2);
    drawIcon16(map, x+4, y+4, REDDIT_LOGO_PART_11, 2);
    drawIcon16(map, x+6, y+4, REDDIT_LOGO_PART_12, 2);
    drawIcon16(map, x, y+6, REDDIT_LOGO_PART_13, 2);
    drawIcon16(map, x+2, y+6, REDDIT_LOGO_PART_14, 2);
    drawIcon16(map, x+4, y+6, REDDIT_LOGO_PART_15, 2);
    drawIcon16(map, x+6, y+6, REDDIT_LOGO_PART_16, 2);
}