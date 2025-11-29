// Sprite.h
#ifndef SPRITE_H
#define SPRITE_H

// Sprite struct and function prototypes
#include <stdint.h>
struct Sprite {
	int spr_x;
	int spr_y;
	int spr_w;
	int spr_h;
	int next_tile;
	int pal_idx;
	int spr_tile;
};
void Sprite_init(struct Sprite* spr, const uint8_t* vram, int offset, int idx);
int Sprite_getNextTile(const struct Sprite* spr);
void Sprite_getShadow(const struct Sprite* spr, const uint8_t* vram, int* shad_map, int screen_w);

#endif // SPRITE_H
