#include <stddef.h>
#include <stdint.h>

void *memset(void *str, int c, size_t n){
    /*fonction qui initialise une zone mémoire à c, octet par octet*/
    uint8_t *zone_modif= str;
    for(size_t i=0; i<n; i++){
        *zone_modif=c;
        zone_modif++;
    }
    return str;
}

void *memcpy(void *dest, const void *src, size_t n){
    /*fonction qui copie une zone mémoire vers une autre*/
    const uint8_t *ptr_copie=src;
    uint8_t *ptr_colle=dest;

    for(size_t i=0; i<n; i++){
        *ptr_colle=*ptr_copie;
        ptr_colle++;
        ptr_copie++;
    }
    return dest;
}

void *memmove(void *dest, const void *src, size_t n){
    /*fonction qui copie proprement d'une zone mémoire vers une autre
    on évite l'overlap*/
    const uint8_t *ptr_copie=src;
    uint8_t *ptr_colle=dest;

    if(ptr_colle<=ptr_copie){
        for(size_t i=0; i<n; i++){
            *ptr_colle=*ptr_copie;
            ptr_colle++;
            ptr_copie++;
        }
    }

    else{
        ptr_colle+=n;
        ptr_copie+=n;

        for(size_t i=n; i>0; i--){
            ptr_colle--;
            ptr_copie--;
            *ptr_colle=*ptr_copie;
        }
    }
    return dest;
}

int memcmp(const void* s1, const void* s2,size_t n){
    /*la fonction renvoie 0 si les deux blocs mémoire sont égaux
    renvoie -1 si le premier bloc est inférieur au deuxième (ordre lexicographique
    c'est à dire si le premier octet différent est inférieur à l'autre)
    renvoie 1 sinon*/
    const uint8_t *ptr1=s1;
    const uint8_t *ptr2=s2;
    
    for(size_t i=0;i<n;i++){
        if(ptr1[i]!=ptr2[i]){
            if(ptr1[i]<ptr2[i]){
                return -1;
            }
            else{
                return 1;
            }
        }
    }
    return 0;
}