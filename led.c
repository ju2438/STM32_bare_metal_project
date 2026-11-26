#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "led.h"
#include "CMSIS/Device/ST/STM32L4xx/Include/stm32l4xx.h"


void led_init(void){
    // /*on active tout d'abord l'horloge pour B et C*/
    // *pointeur_RCC_AHB2ENR |=(1<<1);
    // *pointeur_RCC_AHB2ENR |=(1<<2);
    SET_BIT(RCC->AHB2ENR,((0x3<<1)));

    // /*on configure ensuite PB14 en mode sortie*/
    // *pointeur_GPIOB_MODER |=(1<<28);
    // *pointeur_GPIOB_MODER &=~(1<<29);
    GPIOB->MODER = (GPIOB->MODER | (1<<28)) & ~(1<<29);

    // /*on configure ensuite PC9 en mode sortie*/
    // *pointeur_GPIOC_MODER |=(1<<18); /*force le 18ème à 1*/
    // *pointeur_GPIOC_MODER &=~(1<<19);/*force le 19ème à 0*/
    GPIOC->MODER = (GPIOC->MODER | (1<<18)) & ~(1<<19);
    return;
}


void led(enum LED_STATES state){
    if(state==LED_OFF){
        // /*il faut configurere PC9 en mode entrée*/
        // *pointeur_GPIOC_MODER &=~(1<<18);
        // *pointeur_GPIOC_MODER &=~(1<<19);
        GPIOC->MODER &=~((0x3)<<18);
    }

    if(state==LED_YELLOW){
        // /*on configure PC9 en mode sortie*/
        // *pointeur_GPIOC_MODER |=(1<<18); /*force le 18ème à 1*/
        // *pointeur_GPIOC_MODER &=~(1<<19);/*force le 19ème à 0*/
        GPIOC->MODER = (GPIOC->MODER | (1<<18)) & ~(1<<19);

        // /*bascule à l'état haut*/
        // *pointeur_BSSRC_UP_DWN = (1<<9);
        GPIOC->BSRR =(1<<9);
    }

    if(state==LED_BLUE){
        // /*on configure PC9 en mode sortie*/
        // *pointeur_GPIOC_MODER |=(1<<18); /*force le 18ème à 1*/
        // *pointeur_GPIOC_MODER &=~(1<<19);/*force le 19ème à 0*/
        GPIOC->MODER = (GPIOC->MODER | (1<<18)) & ~(1<<19);

        // /*bascule à l'état bas*/
        // *pointeur_BSSRC_UP_DWN = (1<<25);
        GPIOC->BSRR =(1<<25);
    }

}

void led_g_on(void){
        //*pointeur_BSSRB_UP_DWN =(1<<14);
        GPIOB->BSRR=(1<<14);
    return;
}

void led_g_off(void){
        //*pointeur_BSSRB_UP_DWN =(1<<30);
        GPIOB->BSRR=(1<<30);
    return;
}

uint32_t read_g_state(void){
    uint32_t state=GPIOB->IDR;
    state&=(1<<14);//on masque tous les bits sauf le 14
    state=state>>14;//on récupère la valeur du 14ème bit : PB14
    return state;
}
