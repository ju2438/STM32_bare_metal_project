# pour éviter d'avoir à taper les commandes en entier à chaque fois

set architecture armv7e-m
target ext :2331
mon endian little
mon halt

# TUI interface with asm (disassembled), regs and cmd windows
define split
  layout split
  layout asm
  layout regs
  focus cmd
end

# TUI interface with C/ASM *source*, regs and cmd windows
define ssplit
  layout split
  layout src
  layout regs
  focus cmd
end

define flash
  dont-repeat
  mon reset
  load
end

# Useful function when the processor is in hardfault to see
# where it comes from.
define armex
  printf "EXEC_RETURN (LR):\n",
  info registers $lr
    if ($lr & 0x4)
      printf "Uses PSP 0x%x return.\n", $psp
      set $armex_base = (unsigned*)$psp
    else
      printf "Uses MSP 0x%x return.\n", $msp
      set $armex_base = (unsigned*)$msp
    end

    printf "xPSR            0x%x\n", *($armex_base+7)
    printf "ReturnAddress   0x%x\n", *($armex_base+6)
    printf "LR (R14)        0x%x\n", *($armex_base+5)
    printf "R12             0x%x\n", *($armex_base+4)
    printf "R3              0x%x\n", *($armex_base+3)
    printf "R2              0x%x\n", *($armex_base+2)
    printf "R1              0x%x\n", *($armex_base+1)
    printf "R0              0x%x\n", *($armex_base)
    printf "Return instruction:\n"
    x/i *(unsigned*)($armex_base+6)
    print(unsigned*)f "LR instruction:\n"
    x/i *(unsigned*)($armex_base+5)
end

document armex
ARMv7 Exception entry behavior.
xPSR, ReturnAddress, LR (R14), R12, R3, R2, R1, and R0
end
