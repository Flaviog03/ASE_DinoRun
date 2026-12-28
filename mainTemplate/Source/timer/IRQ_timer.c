/*********************************************************************************************************
**--------------File Info---------------------------------------------------------------------------------
** File name:           IRQ_timer.c
** Last modified Date:  2014-09-25
** Last Version:        V1.00
** Descriptions:        functions to manage T0 and T1 interrupts
** Correlated files:    timer.h
**--------------------------------------------------------------------------------------------------------
*********************************************************************************************************/
#include <string.h>
#include "LPC17xx.h"
#include "timer.h"
#include "../GLCD/GLCD.h" 
#include "../TouchPanel/TouchPanel.h"
#include "../music/music.h"
#include <stdio.h> /*for sprintf*/

void TIMER0_IRQHandler (void)
{
	
  LPC_TIM0->IR = 1;			/* clear interrupt flag */
  return;
}

void TIMER1_IRQHandler (void)
{
  LPC_TIM1->IR = 1;			/* clear interrupt flag */
  return;
}

void TIMER2_IRQHandler (void)
{
	static int counter = 0;
	
	// Posso scrivere sul DACR nei bit VALUE (che vanno dal 6 al 15)
	// Ci entrano perchè la SinTable è a 10 bit
	LPC_DAC->DACR = SinTab[counter++] << 6;
	
	if(counter >= 45)
		counter = 0;
	
	LPC_TIM2->IR = 1;
	return;
}

void TIMER3_IRQHandler (void)
{
	disable_timer(2);		// Stoppiamo il suono (l'onda sul DAC)
	LPC_TIM3->IR = 1;
	return;
}
/******************************************************************************
**                            End Of File
******************************************************************************/
