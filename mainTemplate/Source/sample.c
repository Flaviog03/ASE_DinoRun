	/****************************************Copyright (c)****************************************************
**                                      
**                                 http://www.powermcu.com
**
**--------------File Info---------------------------------------------------------------------------------
** File name:               main.c
** Descriptions:            The GLCD application function
**
**--------------------------------------------------------------------------------------------------------
** Created by:              AVRman
** Created date:            2010-11-7
** Version:                 v1.0
** Descriptions:            The original version
**
**--------------------------------------------------------------------------------------------------------
** Modified by:             Flavio Grammatico
** Modified date:           26/12/2026
** Version:                 v2.0
** Descriptions:            dinoRun replica
**
*********************************************************************************************************/

/* Includes ------------------------------------------------------------------*/
#include "LPC17xx.h"
#include "GLCD/GLCD.h" 
#include "TouchPanel/TouchPanel.h"
#include "timer/timer.h"
#include "RIT/RIT.h"
#include "adc/adc.h"
#include "joystick/joystick.h"
#include "button_EXINT/button.h"
#include "music/music.h"
#include "grinch/grinch.h"
#include "UI/ui.h"

#ifdef SIMULATOR
extern uint8_t ScaleFlag; // <- ScaleFlag needs to visible in order for the emulator to find the symbol (can be placed also inside system_LPC17xx.h but since it is RO, it needs more work)
#endif

#define MOCK_SCHEDA 1													// Serve per capire se fare la calibrazione del TP o no

/* --- STRUTTURE --- */
typedef enum game_states{
	READY,
	PAUSE,
	PLAY
}game_states_t;

typedef enum panels{
	PLAYGROUND,
	STATISTICS
}panel_t;

typedef struct tp_control_flag{
	Coordinate coordinates;
	int flag;
}tp_control_flag_t;

/* --- VARIABILI GLOBALI --- */
extern volatile direction_t detectedDirection;			// Viene aggiornata da IRQ_RIT con la direzione del joystick designata
extern volatile int KEY1;
extern volatile int KEY2;
extern volatile int INT0;
extern volatile int flagTP;

static tp_control_flag_t lastTouch;														// Serve a capire se un determinato punto del TP era già stato toccato al precedente tick del RIT
static statusBar_t statusBarValues;
static int totalTimeAdded;													// Per statistiche di gioco

Coordinate calibrationConstants[3] = {
	{0x02FF, 0x0233},
	{0x0310, 0x0D72},
	{0x0CA9, 0x097f}
};

int main(void)
{
	/* --- inizializzazione variabili utili ---*/
	
	game_states_t currentState = READY;
	panel_t activePanel = PLAYGROUND;
	
	int jumpCounter = 0;
	
	/* --- fine inizializzazione variaibli --- */
	
	/* --- Inizializzazione driver --- */
	
  SystemInit();  												/* System Initialization (i.e., PLL)  */
	joystick_init();
	BUTTON_init();
  LCD_Initialization();
	init_RIT(0x004C4B40);									/* RIT Initialization 50 msec       	*/
	
	ADC_init();														/* ADC Initialization									*/
	
	// Quando P0.26 è 0b10 -> AOUT
	LPC_PINCON->PINSEL1 |= (1 << 21);			// Imposta bit 21 a 1		
	LPC_PINCON->PINSEL1 &= ~(1 << 20);		// Imposta bit 20 a 0
	LPC_GPIO0->FIODIR   |= (1 << 26);
	
  TP_Init();
	
	if(MOCK_SCHEDA){
		setCalibrationMatrix(&DisplaySample[0],&calibrationConstants[0],&matrix);
	}
	else
		TouchPanel_Calibrate();
	
	/* --- fine inizializzazione driver --- */
	
	// LCD_Clear(White);
	// GUI_Text(0, 280, (uint8_t *) " touch here : 1 sec to clear  ", Red, White);
	// LCD_DrawLine(0, 0, 200, 200, White);
	
	/* 25 fps = 1/25 spf = 40 ms */
	
	// Inizializzazione timer
	init_timer(0,0x000F4240 ); 						    // 40ms * 25MHz = 1 000 000 ~= 0x000F4240
	init_timer(1,0x017D7840);									// 1s * 25MHz = 25 000 000 ~= 0x017D7840
	init_timer(2,0x01);
	init_timer(3,0x01);
	
	// Abilitazione timer
	enable_timer(0);											/* T0 enabled - per frame di gioco		*/
	enable_RIT();													/* RIT enabled												*/
	
	// Timer 2 e 3 si vanno abilitati solo quando devo riprodurre un suono
	// enable_timer(2);	
	// enable_timer(3);

	LPC_SC->PCON |= 0x1;									/* power-down	mode										*/
	LPC_SC->PCON &= ~(0x2);						
	
	// Setup schermo
	setupScreen();
	
	// drawOnScreen(0, 0, 12, 14, grinch[0], paletteGioco, 5, 1);
	
	// StatusBarValues initialization
	statusBarValues.HI = statusBarValues.SCR = 0;
	statusBarValues.MUL = 1;
	statusBarValues.TIME = 10;
	printStatusBar(&statusBarValues);
	totalTimeAdded = 0;
	
  while (1)	
  {
		__ASM("wfi");
		
		// Gestione pulsanti
		
		// Avvio partita
		if(INT0){
			INT0 = 0;
			if(currentState == READY && activePanel == PLAYGROUND){
				drawClippedRectangle(16, 72, 205, 90, paletteGioco[cieloTrasparente]);
				switchButtonState();				// Attivo bottone per +10s
				currentState = PLAY;
				enable_timer(1);						// Timer 1 va abilitato solo quando parte la partita
			}
		}
		
		// Logica play/pausa
		if(KEY1){
			KEY1 = 0;
			
			if(currentState == PAUSE && activePanel == PLAYGROUND){
				switchButtonState();
				currentState = PLAY;
				enable_timer(1);
			}
			else if(currentState == PLAY && activePanel == PLAYGROUND){
				switchButtonState();
				currentState = PAUSE;
				disable_timer(1);
			}
		}
		
		// Logica salti
		if(KEY2){
			KEY2 = 0;
			
			if(currentState == PLAY  && activePanel == PLAYGROUND && jumpCounter < 2){
				jumpCounter++;

				NOTE n;
				n.duration = time_semibiscroma;
				n.freq = a3;
				playNote(n);
				BOOL isP = isNotePlaying();
			}
		}
		
		// Gestione logica bonus
		if(detectedDirection != NONE){
			direction_t dir = detectedDirection;		// Copia locale
			detectedDirection = NONE;								// Azzeramento
			
			// Controllo dello stato del gioco & finestra bonus attiva
		}
		
		// Gestione polling TP
		if(flagTP){			
			flagTP = 0;
			
			if(getDisplayPoint(&display, Read_Ads7846(), &matrix)){ // Se ricevo una lettura valida
				if(lastTouch.flag < 3)
					lastTouch.flag++; // Blocco tocchi accidentali : serve un tocco prolungato per conferma
				
				if(lastTouch.flag == 2){			
					// Logica protezione per letture multiple con dito giù
					
					lastTouch.coordinates.x = display.x;				// Salvataggio coordinate per debug
					lastTouch.coordinates.y = display.y;				// Salvataggio coordinate per debug
					
					// Controllo dove cade il tocco
					// Logica di gioco: il tempo può essere aggiunto solo mentre si è in PLAY
					// Logica di gioco: al massimo si può raggiungere un tempo di gioco di 60 sec
					if(isTouchInAddTime(display.x, display.y) && currentState == PLAY && activePanel == PLAYGROUND){
						if(statusBarValues.TIME + 10 > 60){
							totalTimeAdded += 60 - statusBarValues.TIME;
							statusBarValues.TIME = 60;
						}
						else{
							statusBarValues.TIME += 10;
							totalTimeAdded += 10;
						}
					
						updateTime(&statusBarValues);
					}
					
					if(isTouchInFn(display.x, display.y) && currentState != PAUSE){
						if(activePanel == PLAYGROUND){
							activePanel = STATISTICS;
							
							if(currentState == PLAY){
								disable_timer(1);					// Disattivo timer di gioco
								switchButtonState();			// Disabilito pulsante addTime
							}
							
							setupStatsFrame(statusBarValues, totalTimeAdded);
						}
						else{
							activePanel = PLAYGROUND;
							
							if(currentState == PLAY){
								enable_timer(1);
								switchButtonState();
							}
							setupPlayFrame(currentState == READY);
						}
					}
				}
			}
			else{ // Rilascio
				lastTouch.flag = 0;
			}
		}
		
		
  }
}

/*********************************************************************************************************
      END FILE
*********************************************************************************************************/
