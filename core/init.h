#ifndef INIT_H
#define INIT_H

# include <stdint.h>

extern uint32_t __bss_start;
extern uint32_t __bss_end;

void init_bss();


#endif
