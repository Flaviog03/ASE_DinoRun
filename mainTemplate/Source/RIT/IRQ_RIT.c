/*********************************************************************************************************
**--------------File Info---------------------------------------------------------------------------------
** File name:           IRQ_RIT.c
** Last modified Date:  2014-09-25
** Last Version:        V1.00
** Descriptions:        functions to manage T0 and T1 interrupts
** Correlated files:    RIT.h
**--------------------------------------------------------------------------------------------------------
*********************************************************************************************************/
#include "LPC17xx.h"
#include "RIT.h"
#include "../timer/timer.h"
#include "../joystick/joystick.h"
#include "../adc/adc.h"

/******************************************************************************
** Function name:		RIT_IRQHandler
**
** Descriptions:		REPETITIVE INTERRUPT TIMER handler
**
** parameters:			None
** Returned value:		None
**
******************************************************************************/

/* --- VARIABILI GLOBALI --- */
volatile direction_t detectedDirection;
volatile int KEY1;
volatile int KEY2;
volatile int INT0;
volatile int flagTP;

void RIT_IRQHandler (void)
{
	/* --- Button Debouncing --- */
	static int downINT0 = 0;			// Primo avvio del gioco
	static int downKEY1 = 0;			// Pause/Play
	static int downKEY2 = 0;			// Jump
	
	// KEY1
	if((LPC_PINCON->PINSEL4 & (1 << 22)) == 0){	// KEY1 è in modalità GPIO (debounce in atto)
		downKEY1++;
		if((LPC_GPIO2->FIOPIN & (1<<11)) == 0){   // KEY1 è ancora premuto (attivo basso)
			if(downKEY1 == 1){
				/* Primo tick RIT: pressione confermata! */
				KEY1 = 1;
			}
		}
		else {	/* button released */
			downKEY1 = 0;
			LPC_PINCON->PINSEL4 |= (1 << 22);   /* Rimette il pin in modalità EINT1 */
			LPC_SC->EXTINT = (1 << 1);          /* Cancella potenziale flag EINT1 pendente */
			NVIC_ClearPendingIRQ(EINT1_IRQn);   /* Cancella potenziale richiesta in coda nell'NVIC */
			NVIC_EnableIRQ(EINT1_IRQn);         /* Riabilito l'interrupt */
		}
	}
	
	// KEY2
	if((LPC_PINCON->PINSEL4 & (1 << 24)) == 0){	// KEY2 è in modalità GPIO (debounce in atto)
		downKEY2++;
		if((LPC_GPIO2->FIOPIN & (1<<12)) == 0){   // KEY2 è ancora premuto (attivo basso)
			if(downKEY2 == 1){
				/* Primo tick RIT: pressione confermata! */
				KEY2 = 1;
			}
		}
		else {	/* button released */
			downKEY2=0;			
			LPC_PINCON->PINSEL4    |= (1 << 24);     /* External interrupt 0 pin selection */
			LPC_SC->EXTINT = (1 << 2);							 // 
			NVIC_ClearPendingIRQ(EINT2_IRQn);				 
			NVIC_EnableIRQ(EINT2_IRQn);							 /* disable Button interrupts			*/
			
		}
	}
	
	// INT0
	if((LPC_PINCON->PINSEL4 & (1 << 20)) == 0){	// INT0 è in modalità GPIO (debounce in atto)
		downINT0++;
		if((LPC_GPIO2->FIOPIN & (1<<10)) == 0){   // INT0 è ancora premuto (attivo basso)
			if(downINT0 == 1){
				/* Primo tick RIT: pressione confermata! */
				INT0 = 1;
			}
		}
		else {	/* button released */
			downINT0=0;	
			LPC_PINCON->PINSEL4    |= (1 << 20);     /* External interrupt 0 pin selection */			
			LPC_SC->EXTINT = 1;
			NVIC_ClearPendingIRQ(EINT0_IRQn);
			NVIC_EnableIRQ(EINT0_IRQn);							 /* disable Button interrupts			*/
		}
	}
	
	/* --- JOYSTICK Polling --- */
	static int down   = 0;
	static int left   = 0;
	static int right  = 0;
	static int up     = 0;
	static int center = 0;
	
	/* P1.25 SELECT -> Reset the system after decoding */
	if ((LPC_GPIO1->FIOPIN & (1 << 25)) == 0) {
		center++;
		if (center == 1) {
			detectedDirection = CENTER;
		}
	}
	else {
		center = 0;
	}
	/* P1.26 DOWN -> Immediately decode the current sequence */
	if ((LPC_GPIO1->FIOPIN & (1 << 26)) == 0) {
		down++;
		if (down == 1) {
			detectedDirection = DOWN;
			
		}
	}
	else {
		down = 0;
	}

	/* P1.27 LEFT -> Enter a dot (0) */
	if ((LPC_GPIO1->FIOPIN & (1 << 27)) == 0) {
		left++;
		if (left == 1) {
			detectedDirection = LEFT;
			
		}
	}
	else {
		left = 0;
	}

	/* P1.28 RIGHT -> Enter a dash (1) */
	if ((LPC_GPIO1->FIOPIN & (1 << 28)) == 0) {
		right++;
		if (right == 1) {
			detectedDirection = RIGHT;
			
		}
	}
	else {
		right = 0;
	}

	/* P1.29 UP -> Clear the current sequence */
	if ((LPC_GPIO1->FIOPIN & (1 << 29)) == 0) {
		up++;
		if (up == 1) {
			detectedDirection = UP;
			
		}
	}
	else {
		up = 0;
	}
	
  
	ADC_start_conversion();
	
	/* --- TP Polling --- */
	flagTP = 1;
	
	LPC_RIT->RICTRL |= 0x1;	/* clear interrupt flag */
}
/******************************************************************************
**                            End Of File
******************************************************************************/
