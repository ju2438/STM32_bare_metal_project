MEMORY
{
    FLASH(rx): ORIGIN = 0x08000000, LENGTH = 1M
    SRAM1(wx): ORIGIN = 0x20000000, LENGTH = 96K
    SRAM2(wx): ORIGIN = 0x10000000, LENGTH = 32K
}

/* on ne précise que l'adresse de la première section car on ne connait pas sa taille
et il faut que le linker puisse les placer là où il veut*/

SECTIONS
{   
    .vector : ALIGN(512){
        _s_vector = .;
        irq.o(.vector) /*on place la vector_table ici*/
        _e_vector = .;
    } > SRAM1 AT > FLASH /*pour l'instant on la place en RAM, on la mettra en flash après*/

    .bootloader : {
        core/crt0.o(.text)
    } > FLASH

    .text :{
        _s_text = .;
        *(.text)
        _e_text = .;
    } > SRAM1 AT > FLASH

    .rodata :{
        *(.rodata)
    } > FLASH

    .data :{
        _s_data = .;
        *(.data)
        _e_data = .;
    } > SRAM1 AT > FLASH

    .bss : ALIGN(4) {
        __bss_start = .;
        *(.bss) *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > SRAM1
}

__data_start = LOADADDR(.data);

__vector_start = LOADADDR(.vector);

__text_start = LOADADDR(.text);

_stack = ORIGIN(SRAM2) + LENGTH(SRAM2);

ENTRY(_start)
