.syntax unified
.arch armv7e-m
.cpu cortex-m4

.section .text

.thumb
.thumb_func
.global _start
.global __text_start
.global _s_text
.global _e_text
.global __data_start
.global _s_data
.global _e_data
.global __vector_start
.global _s_vector
.global _e_vector




_start:
    ldr sp, =_stack

    @on copie maintenant .text .vector et .data depuis la flash vers la RAM
    @copie de .vector
    ldr r0, =__vector_start@début en FLASH
    ldr r1, =_s_vector@début en SRAM1
    ldr r2, =_e_vector@fin en SRAM1
    bl _move_mem
    
    @copie de .text
    ldr r0, =__text_start@début en FLASH
    ldr r1, =_s_text@début en SRAM1
    ldr r2, =_e_text@fin en SRAM1
    bl _move_mem

    @copie de .data
    ldr r0, =__data_start@début en FLASH
    ldr r1, =_s_data@début en SRAM1
    ldr r2, =_e_data@fin en SRAM1
    bl _move_mem

    bl init_bss

    ldr r0, =main
    bx r0
    b _exit

_move_mem:
    loop:
        @on regarde si on a copié toutes les données
        cmp r1, r2
        beq end

        @écrit en ram
        ldr r3, [r0]@on récupère l'info stockée à l'adresse FLASH
        str r3, [r1]@on l'écrit dans la SRAM1

        @on incrémente les pointeurs
        add r0, r0, #4
        add r1, r1, #4

        @continue la boucle
        b loop

    end:
        bx lr@on a copié toute la mémoire on revient à _start


_exit:
    boucle_infinie:
        mov r0, #1
        mov r1, #2
        cmp r0,r1
        bne boucle_infinie


