#include "CMSIS/Device/ST/STM32L4xx/Include/stm32l4xx.h"
#include <string.h>
#include <stdbool.h>
#include "uart.h"
#include "stm32l4xx.h"

#define APB_CLOCK_HZ 80000000 //hertz
#define BAUDRATE 115200 //Bauds

//variables qui permettent de savoir où afficher les pixels d'interruption
volatile int numero_pixel=0;
volatile int color=2;//2=R, 1=G, 0=B
volatile rgb_color trame_buffer[64];
bool transmission_started=false;

void USART1_IRQHandler(void){
    //interruption déclenchée à chaque fois qu'un octet est envoyé sur USART1
    uint8_t couleur_pixel=USART1->RDR;

    if(transmission_started==false){
        //remise à 0 de trame_buffer
        rgb_color pixel_nul={0,0,0};
        for(int i=0;i<64;i++){
            trame_buffer[i]=pixel_nul;
        }
    }

    //on remet les flags à 0 pour pouvoir lire la prochaine trame si la précédente avait rencontré un problème
    USART1->ICR|=(1<<3);//FECF (Framming Error)
    USART1->ICR|=(1<<1);//ORECF (Overrun Error)

    if(couleur_pixel==0xff){
        numero_pixel=0;
        color=2;
        transmission_started=true;
        
    } 
    else{
        if((read_bite(USART1->ISR,1)==0) & (read_bite(USART1->ISR,3)==0) & transmission_started){//attend la prochaine trame si erreur de transmission
            if(color==2) trame_buffer[numero_pixel].r=(uint8_t) couleur_pixel;
            if(color==1) trame_buffer[numero_pixel].g=(uint8_t) couleur_pixel;
            if(color==0) trame_buffer[numero_pixel].b=(uint8_t) couleur_pixel;

            //on met à jour la valeur du prochain pixel
            if(color==0){
                color=2;
                numero_pixel++;
            }
            else color--;

            if(numero_pixel==64){
                numero_pixel=0;
                for(int i=0;i<64;i++){
                    trame_desiree[i]=trame_buffer[i];//on met à jour la trame à afficher lorsqu'on a tout reçu
                }
                transmission_started=false;
            }      
        }    
    }    
}

void uart_init(int baudrate){
    //activation de l'horloge pour GPIOBEN
    RCC->AHB2ENR |=(1<<1);

    //activation horloge bus APB2
    RCC->APB2ENR |=(1<<14);

    //on déclare ensuite le mode fonction alternative sur les broches de GPIOB
    GPIOB->MODER |=(1<<13); // on passe à 1 PB6 (bit poids fort)
    GPIOB->MODER &=~(1<<12); // on passe à 0 PB6 (bit poids faible)
    GPIOB->MODER |=(1<<15); // on passe à 1 PB7 (bit poids fort)
    GPIOB->MODER &=~(1<<14); // on passe à 0 PB7 (bit poids faible)

    //on déclare le mode USART (AF7) comme fonction alternative
    GPIOB->AFR[0] &= ~((0xF << 24) | (0xF << 28)); // efface les bits de PB6 et PB7
    GPIOB->AFR[0] |=  ((7 << 24)   | (7 << 28));   // configure AF7 pour PB6 et PB7


    //spécifier que l'on veut utiliser l'horloge PCLK pour USART1
    RCC->CCIPR &=~(0x3); //j'espère que la notation fonctionne !

    //reset du port série 
    RCC->APB2RSTR |=(1<<14); //active
    RCC->APB2RSTR &=~(1<<14); //désactive

    //vitesse port série à 115200 bauds et oversampling de 16
    USART1->BRR = APB_CLOCK_HZ / baudrate; //j'espère que c'est bien 80MHz
    USART1->CR1 &=~(1<<15); //le bit est déjà à 0 mais on l'impose pour le geste !

    //activer l'USART (à la fin)
    USART1->CR1 |=(1<<0);
    USART1->CR1 |=(1<<2);
    USART1->CR1 |=(1<<3);

    //partie affichage temps réel image matrice
    NVIC_EnableIRQ(USART1_IRQn);//on active le handler d'interruption qui traite les octets reçus à afficher
    USART1->CR1|=(1<<5);

}

uint32_t read_bite(uint32_t registre, int position){
    uint32_t mask=(1<<position);
    registre &=mask;
    return registre>>position;
}

void uart_putchar(uint8_t c){
    //on vérifie d'abord que USART1 est prêt à transmettre quelque chose
    volatile uint32_t* pointeur_ISR= &USART1->ISR;//pointeur vers le registre ISR
    uint32_t TXE=0;
    while(TXE==0){
        uint32_t registre=*pointeur_ISR;//je sais qu'on a pas vraiment besoin de pointeur_ISR mais ça entraîne à les manipuler
        uint32_t mask=(1<<7);
        registre &=mask;
        TXE=registre>>7;
    }

    //on lui demande ensuite d'envoyer le message
    USART1->TDR = c; //c=8bits sur les 8 premiers bits du registre TDR de USART1

    return;
}

uint8_t uart_getchar(){
    //on attend de recevoir un caractère (1 sur le bit 5 RXNE)
    //on écrit de manière plus optimisée
    uint32_t TXE=0;
    while(TXE==0){
        TXE=read_bite(USART1->ISR,5);//on lit le bit numéro 5 de USART->ISR
    }

    //une fois qu'on a reçu le message on le lit
    uint8_t c=USART1->RDR;
    return c;
}




void uart_puts(const char *s){
    //découpage en entiers de 8 bits puis envoie via uart_putchar
    int i=0;
    bool ilResteDesLettres=true;
    while(ilResteDesLettres){
        uint8_t lettre=s[i];
        if(lettre=='\0'){
            uart_putchar('\n');
            ilResteDesLettres=false;
        }
        else{
            uart_putchar(lettre);
        }
        i++;
    }
    return;
}

void uart_gets(char *s, size_t size){
    //on ajoute les résultats de uart_getchar à s tant qu'on en a pas récupéré size
    size_t current_element=0;
    while(current_element<size){
        uint8_t lettre=uart_getchar();
        s[current_element]=lettre;
        current_element+=1;
    }
    return;
}