/*********************************************************************************************************
**--------------File Info---------------------------------------------------------------------------------
** File name:           lib_timer.h
** Last modified Date:  2014-09-25
** Last Version:        V1.00
** Descriptions:        atomic functions to be used by higher sw levels
** Correlated files:    lib_timer.c, funct_timer.c, IRQ_timer.c
**--------------------------------------------------------------------------------------------------------
*********************************************************************************************************/
#include "LPC17xx.h"
#include "timer.h"

void enable_timer( uint8_t timer_num )
{
	switch (timer_num)
	{
		case 0:
			LPC_TIM0->TCR = 1;
			break;
		case 1:
			LPC_TIM1->TCR = 1;
			break;
		case 2:
			LPC_TIM2->TCR = 1;
			break;
		case 3:
			LPC_TIM3->TCR = 1;
			break;
		default:
			break;
	}
  return;
}


void disable_timer( uint8_t timer_num )
{
  switch (timer_num)
	{
		case 0:
			LPC_TIM0->TCR = 0;
			break;
		case 1:
			LPC_TIM1->TCR = 0;
			break;
		case 2:
			LPC_TIM2->TCR = 0;
			break;
		case 3:
			LPC_TIM3->TCR = 0;
			break;
		default:
			break;
	}
  return;
}


void reset_timer( uint8_t timer_num )
{
	uint32_t regVal;
	
	switch (timer_num)
	{
		case 0:
			regVal = LPC_TIM0->TCR;
			regVal |= 0x02;
			LPC_TIM0->TCR = regVal;
			break;
		case 1:
			regVal = LPC_TIM1->TCR;
			regVal |= 0x02;
			LPC_TIM1->TCR = regVal;
			break;
		case 2:
			regVal = LPC_TIM2->TCR;
			regVal |= 0x02;
			LPC_TIM2->TCR = regVal;
			break;
		case 3:
			regVal = LPC_TIM3->TCR;
			regVal |= 0x02;
			LPC_TIM3->TCR = regVal;
			break;
		default:
			break;
	}
  return;
}

uint32_t init_timer ( uint8_t timer_num, uint32_t TimerInterval )
{
  if ( timer_num == 0 )
  {
		LPC_TIM0->MR0 = TimerInterval;
		LPC_TIM0->MCR = 3; 

		NVIC_EnableIRQ(TIMER0_IRQn);
		NVIC_SetPriority(TIMER0_IRQn,3);
		return (1);
  }
  else if ( timer_num == 1 )
  {
		LPC_TIM1->MR0 = TimerInterval;
		LPC_TIM1->MCR = 3;				/* 0b11 -> Interrupt & Reset  */

		NVIC_EnableIRQ(TIMER1_IRQn);
		NVIC_SetPriority(TIMER1_IRQn, 3);
		return (1);
  }
	else if (timer_num == 2)
	{
		LPC_SC->PCONP |= (1 << 22);		// Abilitazione TIMER (al reset nasce impostato a 0)
		LPC_TIM2->MR0 = TimerInterval;
		LPC_TIM2->MCR = 3;
		
		NVIC_EnableIRQ(TIMER2_IRQn);
		NVIC_SetPriority(TIMER2_IRQn, 0);
	return (1);
	}
	else if (timer_num == 3)
	{
		LPC_SC->PCONP |= (1 << 23);		// Abilitazione TIMER (al reset nasce impostato a 0)
		LPC_TIM3->MR0 = TimerInterval;
		LPC_TIM3->MCR = 7;		// 0b111 -> Interrupt & Reset & Stop
		NVIC_EnableIRQ(TIMER3_IRQn);
		NVIC_SetPriority(TIMER3_IRQn, 1);
	return (1);
	}
  return (0);
}

