PREFIX = arm-none-eabi-
CC = $(PREFIX)gcc
AS = $(PREFIX)as
LD = $(PREFIX)gcc
GDB = $(PREFIX)gdb

# Options liées à l'architecture pour l'assembleur
TARGET_MACH = -mcpu=cortex-m4 -mthumb

# Options liées à l'architecture pour la compilation C
TARGET_ARCH = -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16

# Options pour la compilation C
CFLAGS = -g -Wall -Wextra -Werror -Og -std=gnu99 -ffreestanding

# Options pour le préprocesseur C
CPPFLAGS = -MD -MP -I.
CPPFLAGS += -ICMSIS/Device/ST/STM32L4xx/Include -ICMSIS/Include
CPPFLAGS += -DSTM32L475xx

# Options pour l'assembleur
ASFLAGS = -g

# Options pour l'éditeur de liens
LDFLAGS  = -g -nostdlib -T core/ld_ram.lds
LDFLAGS += $(TARGET_ARCH)
LDLIBS = -lgcc

# Définition de l'exécutable et des objets le composant
EXE  = main.elf

# Liste de .o nécessaires à votre programme et qu'on veut créer à partir des .c
OBJS = core/crt0.o core/init.o main.o memfuncs.o led.o uart.o matrix.o irq.o buttons.o image.o timers.o clocks.o



# Cible par défaut
all: $(EXE)

#Règle pour fabriquer un .o à partir d'un .raw
%.o:%.raw
	$(PREFIX)objcopy -I binary -O elf32-littlearm -B arm --rename-section .data=.rodata $< $@

# Règles spécifique, on pourrait la supprimer, le seul intérêt est de refaire l'édition des liens si ld_ram.lds est modifié
$(EXE): $(OBJS) $(OBJS_PROCT) core/ld_ram.lds 
	$(CC) $(LDFLAGS) $(OBJS) $(OBJS_PROCT) $(LDLIBS) -o $@

objdump: $(EXE) 
	$(PREFIX)objdump -f $<
	$(PREFIX)objdump -h $<
	$(PREFIX)objdump -d $<

clean:
	-rm -f $(OBJS) $(OBJS:.o=.d) $(EXE)

connect:
	#on configure d'abord le port série en 38400 bauds 8 bits pas de bit de parité et 1 bit de stop
	sh ./stty.sh
	JLinkGDBServer -if swd -device "STM32L475VG" -speed auto -ir -LocalhostOnly

debug:
	$(PREFIX)gdb -x core/stm32-4se.gdb $(EXE)

.PHONY: clean startgdbserver

# Pour automatiser le calcul des dépendances
-include $(OBJS:.o=.d)
-include $(OBJS_PROCT:.o=.d)


######################################################################################
# module UART
# on exécute les commandes dans cet ordre pour pouvoir interragir avec putty
putty:
	putty -serial /dev/ttyACM0 -sercfg 38400,8,n,1,N &

flash:
	printf "r\nloadfile $(EXE)\nr\ng\nexit\n" > flash.jlink
	JLinkExe -device STM32L475VG -if SWD -autoconnect 1 -speed auto -CommanderScript flash.jlink


	
