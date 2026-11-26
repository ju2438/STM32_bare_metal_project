#include <stdio.h>
#include <stdlib.h>
#include "core/init.h"
#include "memfuncs.h"
#include "led.h"
#include "clocks.h"
#include "uart.h"
#include "matrix.h"
#include "irq.h"
#include "buttons.h"
#include "timers.h"



#define LATENCE 1000000
#define FREQ_MATRICE 2083 //raffraichissement de la matrice tous les 60ème de seconde donc des lignes tous les 8*60ème de seconde

extern rgb_color _binary_image_raw_start;
volatile rgb_color trame_desiree[64];

volatile int ligne=0;

int main(){
    clocks_init();
    led_init();
    irq_init();
    uart_init(38400);
    matrix_init();
    button_init();//attention !! led init doit être avant bouton_init pour le handler de la led verte
    

    //définit priorités (USART1 prioritaire sur TIM2 car TIM2 est long à exécuter et peut opérer avec du retard)
    NVIC_SetPriority(USART1_IRQn,0);
    NVIC_SetPriority(TIM2_IRQn,1);

    asm volatile("nop");
    //partie matrice pixels
    test_pixels();

    for(int j=0;j<1000;j++){
        for(int i=0;i<8;i++){
            affiche_image(&_binary_image_raw_start,i);
        }
    }
    
    
    affiche_rien();

    char message_fin[40]="fin de la procédure\n";
    uart_puts(message_fin); 
    
    timer_init(FREQ_MATRICE);

    while(1);
        
    return 0;
}