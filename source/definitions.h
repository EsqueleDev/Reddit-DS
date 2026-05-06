#include <stdio.h>
#include <string.h>

#include <font8x8.h>
#include <blocks-tile.h>
#include <icons.h>

#define base (sizeof(font8x8Tiles) / 32)
#define baseIcons (sizeof(font8x8Tiles) / 32 + sizeof(blocks_tileTiles) / 32)

#define NULL_SPACE (baseIcons)
#define ICON_WIFION (baseIcons + 4)
#define ICON_WIFIOFF   (baseIcons + 8)
#define ICON_BACK    (baseIcons + 12)
#define ICON_NEXT    (baseIcons + 16)
#define ICON_DOWN    (baseIcons + 20)
#define ICON_UP    (baseIcons + 24)
#define ICON_LOADING    (baseIcons + 28)

#define ICON_BIG_BLOCK_TL    (baseIcons + 32)
#define ICON_BIG_BLOCK_TR    (baseIcons + 36)
#define ICON_BIG_BLOCK_BL    (baseIcons + 40)
#define ICON_BIG_BLOCK_BR    (baseIcons + 44)
#define ICON_BIG_BLOCK_T    (baseIcons + 48)
#define ICON_BIG_BLOCK_L    (baseIcons + 52)
#define ICON_BIG_BLOCK_R    (baseIcons + 56)
#define ICON_BIG_BLOCK_B    (baseIcons + 60)
#define ICON_BIG_BLOCK_EMPTY    (baseIcons + 76)

#define ICON_BIG_BLOCK_BAR_START    (baseIcons + 64)
#define ICON_BIG_BLOCK_BAR_MIDDLE    (baseIcons + 68)
#define ICON_BIG_BLOCK_BAR_END    (baseIcons + 72)

#define BUTTON_A_ICON    (baseIcons + 80)
#define BUTTON_B_ICON    (baseIcons + 84)
#define BUTTON_X_ICON    (baseIcons + 88)
#define BUTTON_Y_ICON    (baseIcons + 92)

#define BUTTON_LEFT_ICON    (baseIcons + 92)
#define BUTTON_RIGHT_ICON    (baseIcons + 96)
#define BUTTON_UP_ICON    (baseIcons + 100)
#define BUTTON_DOWN_ICON    (baseIcons + 104)

#define REDDIT_LOGO_PART_1    (baseIcons + 112)
#define REDDIT_LOGO_PART_2    (baseIcons + 116)
#define REDDIT_LOGO_PART_3    (baseIcons + 120)
#define REDDIT_LOGO_PART_4    (baseIcons + 124)
#define REDDIT_LOGO_PART_5    (baseIcons + 128)
#define REDDIT_LOGO_PART_6    (baseIcons + 132)
#define REDDIT_LOGO_PART_7    (baseIcons + 136)
#define REDDIT_LOGO_PART_8    (baseIcons + 140)
#define REDDIT_LOGO_PART_9    (baseIcons + 144)
#define REDDIT_LOGO_PART_10   (baseIcons + 148)
#define REDDIT_LOGO_PART_11   (baseIcons + 152)
#define REDDIT_LOGO_PART_12   (baseIcons + 156)
#define REDDIT_LOGO_PART_13   (baseIcons + 160)
#define REDDIT_LOGO_PART_14   (baseIcons + 164)
#define REDDIT_LOGO_PART_15   (baseIcons + 168)
#define REDDIT_LOGO_PART_16   (baseIcons + 172)

#define SEARCH_BUTTON_PART_1    (baseIcons + 176)
#define SEARCH_BUTTON_PART_2    (baseIcons + 180)
#define SEARCH_BUTTON_PART_3    (baseIcons + 184)
#define SEARCH_BUTTON_PART_4    (baseIcons + 188)

// Dimensões da tela do NDS
#define SCREEN_WIDTH  32
#define SCREEN_HEIGHT 24

#define TILE_TL  (base + 0)
#define TILE_T   (base + 1)
#define TILE_TR  (base + 2)

#define TILE_L   (base + 3)
#define TILE_C   (base + 4)
#define TILE_R   (base + 5)

#define TILE_BL  (base + 6)
#define TILE_B   (base + 7)
#define TILE_BR  (base + 8)

#define MAX_POSTS 20
#define MAX_CHUNKS 50