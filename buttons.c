#include "buttons.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "stm32l4xx.h"
#include "led.h"


//on ajoute un handler spécifique pour l'exception EXTI15_10_IRQn
void EXTI15_10_IRQHandler(void){
    EXTI->PR1|=(1<<13);//on acquite l'interruption pour dire qu'on la prend en charge
    if(read_g_state()){//PC14 est à 1 donc la led verte est allumée donc on l'éteint
        led_g_off();
    }
    else{
        led_g_on();
    }
}

void button_init(void){
    //active l’horloge du port C
    RCC->AHB2ENR|=(1<<2);
    //configure la broche PC13 en GPIO et en entrée
    GPIOC->MODER&=~((0x3)<<26);
    //active l'horloge pour SYSCFG !!!!
    RCC->APB2ENR|=1;
    //sélectionne la broche PC13 comme source d’IRQ pour EXTI13
    SYSCFG->EXTICR[3]=(SYSCFG->EXTICR[3] &~((0xf)<<4))|(2<<4);
    //configure l’EXTI
    EXTI->IMR1|=(1<<13);//on active les interruptions sur la ligne 13
    EXTI->RTSR1&=~(1<<13);//on ne veut pas de détection de front montant
    EXTI->FTSR1|=(1<<13);//on veut un front descendant
    NVIC_EnableIRQ(EXTI15_10_IRQn);//on déclare que l'exception EXTI15_10_IRQn est autorisée (elle va lancer la fonction EXTI15_10_IRQHandler)

}
