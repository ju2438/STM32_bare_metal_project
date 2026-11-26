#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "matrix.h"
#include "stm32l4xx.h"

#define PULSE_SCK true
#define PULSE_LAT true
#define FREQUENCE_PROCESSEUR 80000000
#define DEMI_PERIODE_SCK 0.000000025
#define GRANDE_PERIODE_LAT 0.000004825
#define PETITE_PERIODE_LAT 0.000000007

extern rgb_color _binary_image_raw_start;

//macros des fonctions des broches
#define PIN_FUNCTIONx(PIN_NAME, GPIOx, bit_number)\
    void PIN_NAME(uint8_t x){\
        if(x==0){\
            GPIOx->ODR&=~(1<<bit_number);\
        }\
        else{\
            GPIOx->ODR|=(1<<bit_number);\
        }\
    }

void test_pixels(){
    //LAT est déjà à 1 cf pulse_LAT et matrix_init
    //on définie ensuite l'état des pixels à envoyer
    // Dégradé de rouge pour la ligne 0 (de faible intensité à gauche à forte intensité à droite)
    const rgb_color ligne2[8] = {
        {(uint8_t)0x0A, 0, 0},
        {(uint8_t)0x0C, 0, 0},
        {(uint8_t)0x0F, 0, 0},
        {(uint8_t)0x3F, 0, 0},
        {(uint8_t)0x7F, 0, 0},
        {(uint8_t)0xAF, 0, 0},
        {(uint8_t)0xCF, 0, 0},
        {(uint8_t)0xFF, 0, 0}
    };
    // Dégradé de vert pour la ligne 1
    const rgb_color ligne1[8] = {
        {0, (uint8_t)0x0A, 0},
        {0, (uint8_t)0x0C, 0},
        {0, (uint8_t)0x0F, 0},
        {0, (uint8_t)0x3F, 0},
        {0, (uint8_t)0x7F, 0},
        {0, (uint8_t)0xAF, 0},
        {0, (uint8_t)0xCF, 0},
        {0, (uint8_t)0xFF, 0}
    };
    // Dégradé de bleu pour la ligne 2
    const rgb_color ligne0[8] = {
        {0, 0, (uint8_t)0x0A},
        {0, 0, (uint8_t)0x0C},
        {0, 0, (uint8_t)0x0F},
        {0, 0, (uint8_t)0x3F},
        {0, 0, (uint8_t)0x7F},
        {0, 0, (uint8_t)0xAF},
        {0, 0, (uint8_t)0xCF},
        {0, 0, (uint8_t)0xFF}
    };
    // Boucle de multiplexage : alterne rapidement entre les 3 lignes
    for(int i=0;i<8;i++){
        if(i%3==0){
            mat_set_row(i, ligne0);
            for(int i=0;i<1000000;i++){
                asm volatile("nop");
            }
        }
        if(i%3==1){
            mat_set_row(i, ligne1);
            for(int i=0;i<1000000;i++){
                asm volatile("nop");
            }
        }
        if(i%3==2){
            mat_set_row(i, ligne2);
            for(int i=0;i<1000000;i++){
                asm volatile("nop");
            }
        }       
    }
}

void affiche_image(rgb_color * pointeur,int ligne){
    //extraction des données du fichier qui commence à _binary_image_raw_start (merci objcopy)
    rgb_color * pointeur_tableau=pointeur;

    //création des types rgb color pour les 8 lignes
    rgb_color contenu_lignes[8][8];//matrice contenant les rgb_color des 8 pixels pour les 8 lignes

    for(int i=0;i<8;i++){//lignes
        for(int j=0;j<8;j++){//pixel
            contenu_lignes[i][j]=(rgb_color) pointeur_tableau[i*8+j];
        }
    }

    mat_set_row(ligne,contenu_lignes[ligne]);
}

void affiche_rien(){
    rgb_color tableau_vide[64];
    rgb_color pixel_eteint={0,0,0};
    for(int i=0;i<64;i++){
        tableau_vide[i]=pixel_eteint;
    }

    for(int i=0;i<8;i++){
        affiche_image(tableau_vide,i);
    }
    
}

//macros pour contrôler les broches 
PIN_FUNCTIONx(SB, GPIOC, 5)
PIN_FUNCTIONx(LAT, GPIOC, 4)
PIN_FUNCTIONx(RST, GPIOC, 3)
PIN_FUNCTIONx(SCK, GPIOB, 1)
PIN_FUNCTIONx(SDA, GPIOA, 4)
PIN_FUNCTIONx(ROW0, GPIOB, 2)
PIN_FUNCTIONx(ROW1, GPIOA, 15)
PIN_FUNCTIONx(ROW2, GPIOA, 2)
PIN_FUNCTIONx(ROW3, GPIOA, 7)
PIN_FUNCTIONx(ROW4, GPIOA, 6)
PIN_FUNCTIONx(ROW5, GPIOA, 5)
PIN_FUNCTIONx(ROW6, GPIOB, 0)
PIN_FUNCTIONx(ROW7, GPIOA, 3)

void matrix_init(){
    //mise en marche des horloges GPIO A B C
    RCC->AHB2ENR=(RCC->AHB2ENR|((0x7)<<0));//on passe les trois premiers bits de AHB2ENR à 1

    //configure les broches GPIO en mode output (01)
    //GPIOC
    GPIOC->MODER=(GPIOC->MODER | (1<<10)) & ~(1<<11); //PC5
    GPIOC->MODER=(GPIOC->MODER | (1<<8)) & ~(1<<9); //PC4
    GPIOC->MODER=(GPIOC->MODER | (1<<6)) & ~(1<<7); //PC3

    //GPIOB
    GPIOB->MODER=(GPIOB->MODER | (1<<4)) & ~(1<<5); //PB2
    GPIOB->MODER=(GPIOB->MODER | (1<<2)) & ~(1<<3); //PB1
    GPIOB->MODER=(GPIOB->MODER | (1<<0)) & ~(1<<1); //PB0

    //GPIOA
    GPIOA->MODER=(GPIOA->MODER | (1<<30)) & ~(1<<31); //PA15
    GPIOA->MODER=(GPIOA->MODER | (1<<14)) & ~(1<<15); //PA7
    GPIOA->MODER=(GPIOA->MODER | (1<<12)) & ~(1<<13); //PA6
    GPIOA->MODER=(GPIOA->MODER | (1<<10)) & ~(1<<11); //PA5
    GPIOA->MODER=(GPIOA->MODER | (1<<8)) & ~(1<<9); //PA4
    GPIOA->MODER=(GPIOA->MODER | (1<<6)) & ~(1<<7); //PA3
    GPIOA->MODER=(GPIOA->MODER | (1<<4)) & ~(1<<5); //PA2

    //configurer la vitesse des ports (très haute vitesse 11)
    //GPIOC
    GPIOC->OSPEEDR|=((0x3)<<10); //PC5
    GPIOC->OSPEEDR|=((0x3)<<8); //PC4
    GPIOC->OSPEEDR|=((0x3)<<6); //PC3

    //GPIOB
    GPIOB->OSPEEDR|=((0x3)<<4); //PC2
    GPIOB->OSPEEDR|=((0x3)<<2); //PC1
    GPIOB->OSPEEDR|=((0x3)<<0); //PC0

    //GPIOA
    GPIOA->OSPEEDR|=((0x3)<<30); //PC15
    GPIOA->OSPEEDR|=((0x3)<<14); //PC7
    GPIOA->OSPEEDR|=((0x3)<<12); //PC6
    GPIOA->OSPEEDR|=((0x3)<<10); //PC5
    GPIOA->OSPEEDR|=((0x3)<<8); //PC4
    GPIOA->OSPEEDR|=((0x3)<<6); //PC3
    GPIOA->OSPEEDR|=((0x3)<<4); //PC2

    //on positionne les sorties à une valeur initiale
    RST(0);
    LAT(1);
    SB(1);//on utilise que BANK1 !!!
    SCK(0);//prend des pulses positifs de demi période 25ns
    SDA(0);//bit de poids fort de la dernière LED puis les suivants
    ROW0(0);
    ROW1(0);
    ROW2(0);
    ROW3(0);
    ROW4(0);
    ROW5(0);
    ROW6(0);
    ROW7(0);

    RST(1);
    init_bank0();

    SB(1);//on utilise que BANK1 !!!

    //on attend au moins 100ms (à 80MHz il faut donc 8e6 pour 100ms)
    for(int i=0;i<FREQUENCE_PROCESSEUR/10;i++){
            asm volatile("nop");
        }

    //passe RST à 1
    RST(1);

}

void pulse_SCK(){
    /*on veut envoyer une à la carte DM163 à une fréquence de 20MHz
    la STM32 fonctionne à une fréquence de 80MHz
    On doit donc attendre 80e6/20e6=4 instructions processeur à chaque pulse
    Rq : fréquence 1Hz --> demi-période 2 instructions processeur*/
    //état bas (pulse positif)
    SCK(0);
    for(int i=0;i<FREQUENCE_PROCESSEUR*DEMI_PERIODE_SCK;i++){
        asm volatile("nop");
    }
    //état haut
    SCK(1);
    for(int i=0;i<FREQUENCE_PROCESSEUR*DEMI_PERIODE_SCK;i++){
        asm volatile("nop");
    }
}

void pulse_LAT(){
    /*fréquence à laquelle on veut rafraichir l'image qu'on envoie
    on a 192 bits à envoyer pour rafraichir l'image (24 LEDS)*(8 BITS)
    On a besoin de 25ns par bit donc 25*192=4800ns, on prend 4825ns pour de la marge*/
    //état haut (pulse négatif)
    LAT(1);
    for(int i=0;i<GRANDE_PERIODE_LAT*FREQUENCE_PROCESSEUR;i++){
        asm volatile("nop");
    }
    //état bas
    LAT(0);
    for(int i=0;i<PETITE_PERIODE_LAT*FREQUENCE_PROCESSEUR;i++){
        asm volatile("nop");
    }
    LAT(1);//on repasse à 1 pour le prochain enregistrement
}

void deactivate_rows(){
    ROW0(0);
    ROW1(0);
    ROW2(0);
    ROW3(0);
    ROW4(0);
    ROW5(0);
    ROW6(0);
    ROW7(0);
}

void activate_row(int row){
    switch(row){
        case 0:
            ROW0(1);
            break;
        case 1:
            ROW1(1);
            break;
        case 2:
            ROW2(1);
            break;
        case 3:
            ROW3(1);
            break;
        case 4:
            ROW4(1);
            break;
        case 5:
            ROW5(1);
            break;
        case 6:
            ROW6(1);
            break;
        case 7:
            ROW7(1);
            break; 
    }
}

uint8_t get_bit(uint8_t byte, int bit){
    /*bit : va de 0 à 7*/
    byte&=(1<<bit);
    byte=byte>>bit;
    return byte;
}

void send_pixel(const rgb_color pixel){
    send_byte(pixel.b);
    send_byte(pixel.g);
    send_byte(pixel.r);
}

void send_byte(uint8_t val){
    //septieme bit
    SDA(get_bit(val,7));//on extrait le 7ème bit de val
    pulse_SCK();//on lance le pulse SCK pour le septième bit
    for(int i=0;i<2*FREQUENCE_PROCESSEUR*DEMI_PERIODE_SCK;i++){
            asm volatile("nop");//on attend 50ns
        }
    
    SDA(get_bit(val,6));//on extrait le 6ème bit de val
    pulse_SCK();
    for(int i=0;i<2*FREQUENCE_PROCESSEUR*DEMI_PERIODE_SCK;i++){
            asm volatile("nop");//on attend 50ns
        }

    SDA(get_bit(val,5));//on extrait le 5ème bit de val
    pulse_SCK();
    for(int i=0;i<2*FREQUENCE_PROCESSEUR*DEMI_PERIODE_SCK;i++){
            asm volatile("nop");//on attend 50ns
        }

    SDA(get_bit(val,4));//on extrait le 4ème bit de val
    pulse_SCK();
    for(int i=0;i<2*FREQUENCE_PROCESSEUR*DEMI_PERIODE_SCK;i++){
            asm volatile("nop");//on attend 50ns
        }

    SDA(get_bit(val,3));//on extrait le 3ème bit de val
    pulse_SCK();
    for(int i=0;i<2*FREQUENCE_PROCESSEUR*DEMI_PERIODE_SCK;i++){
            asm volatile("nop");//on attend 50ns
        }

    SDA(get_bit(val,2));//on extrait le 2ème bit de val
    pulse_SCK();
    for(int i=0;i<2*FREQUENCE_PROCESSEUR*DEMI_PERIODE_SCK;i++){
            asm volatile("nop");//on attend 50ns
        }

    SDA(get_bit(val,1));//on extrait le 1ème bit de val
    pulse_SCK();
    for(int i=0;i<2*FREQUENCE_PROCESSEUR*DEMI_PERIODE_SCK;i++){
            asm volatile("nop");//on attend 50ns
        }

    SDA(get_bit(val,0));//on extrait le 0ème bit de val
    pulse_SCK();
    for(int i=0;i<2*FREQUENCE_PROCESSEUR*DEMI_PERIODE_SCK;i++){
            asm volatile("nop");//on attend 50ns
        }
}

void mat_set_row(int row, const rgb_color *val){
    // Le DM163 est un registre à décalage : le premier envoyé finit au pixel 7.
    // On envoie donc du pixel 7 descendant jusqu'au pixel 0 :
    for(int pixel = 7; pixel >= 0; pixel--){
        send_pixel(val[pixel]);
    }
    // Anti-ghosting : on éteint avant de changer les données
    deactivate_rows();
    pulse_LAT();
    activate_row(row);
}

void init_bank0(){
    //attention on bascule sur bank0
    SB(0);
    /*on envo fois 0xFF car il y a 6(bits/led)*24(leds)=144(bits)=18*8(octets)*/
    for(int i=0;i<18;i++){
        send_byte((0xff));
    }
    pulse_LAT();//pour enregistrer les bits qu'on vient d'envoyer
    SB(1);
}



