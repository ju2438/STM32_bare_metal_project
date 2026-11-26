#ifndef LED_H
#define LED_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>


/*led init*/
/* bus RCC_AHBxENR*/
extern volatile uint32_t* pointeur_RCC_AHB2ENR;

/*PC14 MODE sortie/entrée*/
extern volatile uint32_t* pointeur_GPIOB_MODER;

/*PC9 MODE sortie/entrée*/
extern volatile uint32_t* pointeur_GPIOC_MODER;

/*PC14 état haut/bas led_g_ON/OFF*/
extern volatile uint32_t* pointeur_BSSRB_UP_DWN;

/*PC9 état haut/bas led jaune/bleue*/
extern volatile uint32_t* pointeur_BSSRC_UP_DWN;

/*différents états*/
enum LED_STATES {LED_OFF,LED_YELLOW,LED_BLUE};



void led_init(void);

void led(enum LED_STATES state);

void led_g_on(void);

void led_g_off(void);

uint32_t read_g_state(void);


#endif