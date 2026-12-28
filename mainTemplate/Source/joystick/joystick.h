																			 /*********************************************************************************************************
**--------------File Info---------------------------------------------------------------------------------
** File name:           joystick.h
** Last modified Date:  2018-12-30
** Last Version:        V1.00
** Descriptions:        Prototypes of functions included in the lib_joystick, funct_joystick .c files
** Correlated files:    lib_joystick.c, funct_joystick.c
**--------------------------------------------------------------------------------------------------------       
*********************************************************************************************************/
#ifndef JOYSTICK_H
#define JOYSTICK_H

/* lib_joystick */
void joystick_init(void);



// NONE è il primo elemento perché evitare una falsa pressione
// di UP all'inizializzazione 
typedef enum directions{
	NONE,													
	UP,
	DOWN,
	RIGHT,
	LEFT,
	CENTER
}direction_t;

#endif