#ifndef UI_H
#define UI_H
#define PRESTAZIONI 0
#include "stdint.h"

typedef struct{
	int o_x;
	int o_y;
	uint16_t height;
	uint16_t lenght;
}gameArea_t;

typedef struct statusBar{
	int HI;			// highest score
	int SCR;		// Score
	int TIME;		// Tempo rimasto
	int MUL;		// Moltiplicatore
}statusBar_t;

extern gameArea_t statusBar;
extern gameArea_t sky;
extern gameArea_t buttonsArea;
extern gameArea_t terrainSnow;
extern gameArea_t terrainIce;
extern gameArea_t buttonAddTime;
extern gameArea_t buttonFn;		// Statistiche o torna Indietro

// -- prototipi --
int setupScreen(void);
void setupStatsFrame(statusBar_t statusBarValues, int totalTimeAdded);
void setupPlayFrame(int param);
void printStatusBar(statusBar_t *statusBarValues);
void switchButtonState();
void updateTime(statusBar_t *statusBarValues);
void updateHI(statusBar_t *statusBarValues);
void updateScore(statusBar_t *statusBarValues);
void updateMUL(statusBar_t *statusBarValues);

// Check if the provided coordinates are in the buttonAddTime range
int isTouchInAddTime(uint16_t x, uint16_t y);
int isTouchInFn(uint16_t x, uint16_t y);
#endif