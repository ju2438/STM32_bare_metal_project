#include <stdint.h>
#include "stm32l475xx.h"
#include "irq.h"
#include "led.h"
#include "matrix.h"
#include "timers.h"



void TIM2_IRQHandler(void){
    TIM2->SR&=~(1<<0);//acquite l'interruption pour ne pas rester dedans

    //on affiche chaque ligne au fur et à mesure
    affiche_image(trame_desiree,ligne);
    ligne++;
    if(ligne==8){
        ligne=0;
    }
}

void timer_init(int max_us){
    RCC->APB1ENR1|=(1<<0);//active horloge du bus APB1 TIM2
    RCC->CFGR&=~(0x7<<8);//désactive les divisions de HCLK par rapport à APB2 clock
    //on met les flags du TIM2_SR à 0
    TIM2->SR&=~(0x31<<0);//j'espère qu'on peut les mettre à 0 sans problème
    TIM2->SR&=~(1<<6);
    TIM2->SR&=~(0x15<<9);
    //on active le mode upcounter
    TIM2->CR1&=~(1<<4);//counter used as upcounter
    //on change le prescaler du timer pour compter à la microseconde TIMx_PSC
    TIM2->PSC=79;
    //on définit la valeur du auto reload register (valeur à partir de laquelle on revient à 0)
    TIM2->ARR=max_us;//pas sûr qu'on peut l'écrire comme ça
    //autoriser la génération d'une interruption lors de la maj du timer
    TIM2->DIER|=(1<<0);//UIE update interrupt enable
    NVIC_EnableIRQ(TIM2_IRQn);//active l'interruption TIM2_IRQHandler

    //on allume le timer une fois que tout a bien été paramétré
    TIM2->CR1|=(1<<0);//counter enabled
}

