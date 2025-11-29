// Sprite.c
// Ported from Sprite.cs

#include "Sprite.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>



void Sprite_init(struct Sprite* spr, const uint8_t* vram, int offset, int idx) {
    offset += idx * 8;
    spr->spr_y = ((vram[offset + 0] & 3) << 8) | (vram[offset + 1] << 0);
    spr->spr_h = (vram[offset + 2] >> 0) & 3;
    spr->spr_w = (vram[offset + 2] >> 2) & 3;
    spr->next_tile = vram[offset + 3];
    spr->pal_idx = (vram[offset + 4] >> 4) & 3;
    spr->spr_tile = ((vram[offset + 4] & 7) << 8) | vram[offset + 5];
    spr->spr_x = ((vram[offset + 6] & 1) << 8) | vram[offset + 7];
    spr->spr_h++;
    spr->spr_w++;
    spr->spr_y -= 128;
    spr->spr_x -= 128;
}

int Sprite_getNextTile(const struct Sprite* spr) {
    return spr->next_tile;
}

void Sprite_getShadow(const struct Sprite* spr, const uint8_t* vram, int* shad_map, int screen_w) {
    int pw = spr->spr_w * 8;
    int ph = spr->spr_h * 8;
    for (int i = 0; i < pw * ph; i++) {
        int px = spr->spr_x + i % pw;
        int py = spr->spr_y + i / pw;
        int pptr = px + py * screen_w;
        // shad_map length must be checked by caller
        int tile = i / 8 % spr->spr_w * spr->spr_h + i / (8 * 8 * spr->spr_w);
        tile += spr->spr_tile;
        // int pixel = MenuImage_getPixel(vram, tile, i % pw, i / pw); // stub
        int pixel = 0; // TODO: implement MenuImage_getPixel
        if (pixel == 15) {
            shad_map[pptr] = 1;
        }
    }
}
