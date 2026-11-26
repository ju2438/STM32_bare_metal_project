# include <stdint.h>

extern uint32_t __bss_start;
extern uint32_t __bss_end;

void init_bss(){
    uint32_t *dst=&__bss_start;
    
    while(dst<&__bss_end){
        *dst =0;
        dst++;
    }
}