#include "music.h"
#include "LPC17xx.h"
#include "../timer/timer.h"

// Definita qui la tabella da 45 campioni
const uint16_t SinTab[] = { 512, 583, 653, 720, 783, 840, 892, 936, 971, 998, 1015, 1023, 1020, 1008, 986, 955, 915, 867, 812, 752, 687, 618, 548, 476, 406, 337, 272, 212, 157, 109, 69, 38, 16, 4, 1, 9, 26, 53, 88, 132, 184, 241, 304, 371, 441 };

void playNote(NOTE note)
{
	disable_timer(2);				// Per evitare che durante una pausa suoni la nota di prima
	if(note.freq != pause)
	{
		reset_timer(2);
		init_timer(2, note.freq);
		enable_timer(2);
	}
	reset_timer(3);
	init_timer(3, note.duration);
	enable_timer(3);
}

BOOL isNotePlaying(void)
{
	// NOTA: l'AND permette di guardare solo il bit 0 (counter enable)
	// evitando un falso positivo nel caso in cui sia fermo in stato di reset (0b10)
	return ((LPC_TIM3->TCR & 0x1) != 0);
}
