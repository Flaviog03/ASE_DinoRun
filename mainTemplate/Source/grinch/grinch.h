#ifndef GRINCH_H
#define GRINCH_H
#define SCALING_FACTOR 2
#include "../GLCD/GLCD.h"

/* Indici della palette condivisa (RGB565) */
enum {
	cieloTrasparente = 0,
	verdeGrinch,
	verdeAbeteScuro,
	rossoNatalizio,
	biancoNeve,
	oroGiallo,
	neroContorno,
	marrone,
	azzurroGhiaccio
};

/* Palette condivisa RGB565 allocata in Flash (definita in grinch.c) */
extern const uint16_t paletteGioco[9];

/*
 * Sprite allocati in Flash come matrici piatte di indici nella palette:
 * - grinch[4][12 * 14] : 4 pose 12x14 ([0]=fermo, [1]=corsa 1, [2]=corsa 2, [3]=salto)
 * - paccoRegalo[9 * 9] : ostacolo basso 9x9 (salto singolo)
 * - alberoNatale[10 * 22] : ostacolo alto 10x22 (doppio salto)
 * - fioccoNeve[7 * 7] : elemento sfondo scorrevole 7x7
 */
extern const uint8_t grinch[4][12 * 14];
extern const uint8_t paccoRegalo[9 * 9];
extern const uint8_t alberoNatale[10 * 22];
extern const uint8_t fioccoNeve[7 * 7];

void drawSnowFlakes();
#endif
