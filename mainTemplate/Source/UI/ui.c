#include "ui.h"
#include "stdio.h"
#include "../GLCD/GLCD.h"
#include "../grinch/grinch.h"

/* --- GLOBL VARS --- */

gameArea_t statusBar;
gameArea_t sky;
gameArea_t buttonsArea;
gameArea_t terrainSnow;
gameArea_t terrainIce;
gameArea_t buttonAddTime;
gameArea_t buttonFn;		// Statistiche o torna Indietro
static int isAddTimeActive;

void setupGameArea(gameArea_t *gA, int o_x, int o_y, uint16_t lenght, uint16_t height, uint16_t bgColor){
	gA->o_x = o_x;
	gA->o_y = o_y;
	gA->height = height;
	gA->lenght = lenght;
	
	drawClippedRectangle(o_x, o_y, lenght, height, bgColor);
}

void setupButton(gameArea_t *button, int o_x, int o_y, uint16_t lenght, uint16_t height, uint16_t bgColor){
	setupGameArea(button, o_x, o_y, lenght, height, bgColor);
	rectangularFrame(o_x, o_y, lenght, height, paletteGioco[biancoNeve], 2);
}

// Fa lo switch di colori per il bottone
void switchButtonState(){
	uint16_t bgColor;
	uint16_t fontColor;
	
	if(isAddTimeActive){
		fontColor = paletteGioco[neroContorno];
		bgColor = Grey;
		isAddTimeActive = 0;
	}
	else{
		bgColor = paletteGioco[verdeAbeteScuro];
		fontColor = paletteGioco[biancoNeve];
		isAddTimeActive = 1;
	}
	
	setupButton(&buttonAddTime, 6, 246, 110, 68, bgColor);
	GUI_Text(29, 262, (uint8_t *)"Add Time", fontColor, bgColor);
	GUI_Text(38, 282, (uint8_t *)"(+10s)", fontColor, bgColor);
}

// Funzione interna che disegna la schermata di gioco
void scriviSchermoVuoto(){
	// Setup aree dello schermo
	setupGameArea(&statusBar, 0, 0, MAX_X, 40, paletteGioco[azzurroGhiaccio]);
	setupGameArea(&sky, 0, 40, MAX_X, 200, paletteGioco[cieloTrasparente]);
	setupGameArea(&terrainSnow, 0, 215, MAX_X, 4, paletteGioco[biancoNeve]);
	setupGameArea(&terrainIce, 0, 219, MAX_X, 21, paletteGioco[azzurroGhiaccio]);
	setupGameArea(&buttonsArea, 0, 240, MAX_X, 80, paletteGioco[neroContorno]);
	
	setupButton(&buttonAddTime, 6, 246, 110, 68, Grey);
	setupButton(&buttonFn, 124, 246, 110, 68, paletteGioco[rossoNatalizio]);
	
	// Per chi ha il contorno
	rectangularFrame(0, 0, MAX_X, 40, paletteGioco[neroContorno], 2);
}

// Funzione chiamata dal main per l'inizializzazione, fa da wrapper per altre funzioni interne
int setupScreen(void){
	scriviSchermoVuoto();
	
	// Decorazioni attorno alla scritta
	drawSnowFlakes();
	
	// Scritta d'inizio
	GUI_Text(44, 110, (uint8_t *) "PRESS INT0 TO START", paletteGioco[biancoNeve], paletteGioco[cieloTrasparente]);
	
	// Disegno sprite
	drawOnScreen(24, 187, 12, 14, grinch[0], paletteGioco, SCALING_FACTOR, 1);
	
	// Button aggiungi 10 secondi
	GUI_Text(29, 262, (uint8_t *)"Add Time", paletteGioco[neroContorno], Grey);
	GUI_Text(38, 282, (uint8_t *)"(+10s)", paletteGioco[neroContorno], Grey);

	// Button FN
	GUI_Text(159, 272, (uint8_t *)"Stats", paletteGioco[biancoNeve], paletteGioco[rossoNatalizio]);
	return 1;
}

// Switch tra schermata STATISTICHE e di GIOCO
void setupStatsFrame(statusBar_t statusBarValues, int totalTimeAdded){	
	char buffer[32];
	
	// Ridisegno schermata
	drawClippedRectangle(0, 40, MAX_X, 200, paletteGioco[cieloTrasparente]);
	rectangularFrame(12, 52, 216, 176, paletteGioco[azzurroGhiaccio], 2);
	
	// Scrittura statistiche
	GUI_Text(80, 68, (uint8_t *)"STATISTICS", paletteGioco[oroGiallo], paletteGioco[cieloTrasparente]); 
	
	sprintf(buffer, "Best Score: %05d", statusBarValues.HI);
	GUI_Text(24, 112, (uint8_t *)buffer, paletteGioco[biancoNeve], paletteGioco[cieloTrasparente]); 

	sprintf(buffer, "Time added: %4ds", totalTimeAdded);
	GUI_Text(24, 144, (uint8_t *)buffer, paletteGioco[biancoNeve], paletteGioco[cieloTrasparente]); 

	GUI_Text(48, 188, (uint8_t *) "Tap back to return", paletteGioco[azzurroGhiaccio], paletteGioco[cieloTrasparente]);
	
	setupButton(&buttonFn, 124, 246, 110, 68, paletteGioco[rossoNatalizio]);
	GUI_Text(163, 272, (uint8_t *)"Back", paletteGioco[biancoNeve], paletteGioco[rossoNatalizio]);
}

void setupPlayFrame(int param){
	setupGameArea(&sky, 0, 40, MAX_X, 200, paletteGioco[cieloTrasparente]);
	setupGameArea(&terrainSnow, 0, 215, MAX_X, 4, paletteGioco[biancoNeve]);
	setupGameArea(&terrainIce, 0, 219, MAX_X, 21, paletteGioco[azzurroGhiaccio]);
	
	if(param){ // siamo in ready
		drawSnowFlakes();
		GUI_Text(44, 110, (uint8_t *) "PRESS INT0 TO START", paletteGioco[biancoNeve], paletteGioco[cieloTrasparente]);
	}

	drawOnScreen(24, 187, 12, 14, grinch[0], paletteGioco, SCALING_FACTOR, 1);
	setupButton(&buttonFn, 124, 246, 110, 68, paletteGioco[rossoNatalizio]);
	GUI_Text(159, 272, (uint8_t *)"Stats", paletteGioco[biancoNeve], paletteGioco[rossoNatalizio]);
}

// Stampa la statusBar
void printStatusBar(statusBar_t *statusBarValues){
	updateHI(statusBarValues);
	updateMUL(statusBarValues);
	updateScore(statusBarValues);
	updateTime(statusBarValues);
}

// Aggiorna la scrittura a schermo del tempo di gioco
void updateTime(statusBar_t *statusBarValues){
	char buffer[32];
	sprintf(buffer, "TIME:%3ds", statusBarValues->TIME);
	GUI_Text(144, 22, (uint8_t *)buffer, paletteGioco[cieloTrasparente], paletteGioco[azzurroGhiaccio]);
}

// Aggiorna la scrittura a schermo del punteggio di gioco
void updateScore(statusBar_t *statusBarValues){
	char buffer[32];
	sprintf(buffer, "SCR:%05d", statusBarValues->SCR);
	GUI_Text(8, 22, (uint8_t *)buffer, paletteGioco[cieloTrasparente], paletteGioco[azzurroGhiaccio]);
}

void updateMUL(statusBar_t *statusBarValues){
	char buffer[32];
	sprintf(buffer, "MUL:x%d", statusBarValues->MUL);
	GUI_Text(144, 4, (uint8_t *)buffer, paletteGioco[cieloTrasparente], paletteGioco[azzurroGhiaccio]);
}

void updateHI(statusBar_t *statusBarValues){
	char buffer[32];
	sprintf(buffer, "HI:%05d", statusBarValues->HI);
	GUI_Text(8, 4, (uint8_t *)buffer, paletteGioco[cieloTrasparente], paletteGioco[azzurroGhiaccio]);
}


// Controlla se il tocco registrato è nel box designato dal bottone
int checkIfButtonIsPressed(uint16_t x, uint16_t y, gameArea_t button){
	if(x >= button.o_x && x <= button.o_x + button.lenght)
		if(y >= button.o_y && y <= button.o_y + button.height)
			return 1;
	return 0;
}

// Wrapper per checkIfButtonIsPressed
int isTouchInAddTime(uint16_t x, uint16_t y){
	return checkIfButtonIsPressed(x, y, buttonAddTime);
}

// Wrapper per checkIfButtonIsPressed
int isTouchInFn(uint16_t x, uint16_t y){
	return checkIfButtonIsPressed(x, y, buttonFn);
}