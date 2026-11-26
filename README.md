# README generated with AI (Gemini)

# STM32 Bare-Metal Embedded Project — STM32L475VG (Cortex-M4)

A complete **100% bare-metal firmware** developed from the ground up (no HAL, no BSP, no RTOS, and without the standard C runtime library) for the **STM32L475VGT6** microcontroller (ARM Cortex-M4 with hardware FPU), targeting the **B-L475E-IOT01A** board (*Discovery kit IoT node*).

This project directly manipulates memory-mapped registers to drive the underlying hardware: bootloader runtime and assembly startup, memory relocation (Flash to RAM), vector table relocation (VTOR), system clocks and PLL configuration, nested vectored interrupt controller (NVIC), external interrupts (EXTI), asynchronous serial communications (USART1), hardware timers (TIM2), user LEDs, button, and an **8x8 RGB LED matrix** driven by a dedicated **DM163** constant-current controller.

---

## 📋 Table of Contents

- [Key Features](#-key-features)
- [Target Hardware](#-target-hardware)
- [Architecture & Boot Sequence](#-architecture--boot-sequence)
  - [Memory Layout (ld_ram.lds)](#memory-layout-ld_ramlds)
  - [Assembly Startup Sequence (crt0.s)](#assembly-startup-sequence-crt0s)
  - [Interrupt Vector Table & VTOR Relocation (irq.c)](#interrupt-vector-table--vtor-relocation-irqc)
- [Modules & Peripheral Drivers](#-modules--peripheral-drivers)
  - [8x8 RGB LED Matrix Driver (matrix.c)](#8x8-rgb-led-matrix-driver-matrixc)
  - [Hardware Timer & Display Multiplexing (timers.c)](#hardware-timer--display-multiplexing-timersc)
  - [UART Serial Driver & Streaming (uart.c)](#uart-serial-driver--streaming-uartc)
  - [User Button & External Interrupts (buttons.c)](#user-button--external-interrupts-buttonsc)
  - [System Clocks & Flash Latency (clocks.c)](#system-clocks--flash-latency-clocksc)
  - [Freestanding Memory Functions (memfuncs.c)](#freestanding-memory-functions-memfuncsc)
- [Project Directory Structure](#-project-directory-structure)
- [Prerequisites & Toolchain Setup](#-prerequisites--toolchain-setup)
- [Building & Flashing](#-building--flashing)
  - [Compiling](#compiling)
  - [Flashing Firmware](#flashing-firmware)
  - [Debugging with GDB & J-Link](#debugging-with-gdb--j-link)
  - [Serial Communication](#serial-communication)
- [UART Matrix Image Streaming Protocol](#-uart-matrix-image-streaming-protocol)

---

## 🚀 Key Features

- **Pure Bare-Metal Implementation**: Built using `-ffreestanding` and `-nostdlib`. No ST HAL or LL libraries, no CMSIS initialization files, no external C library runtime.
- **Custom Linker Script & Bootloader**:
  - Custom linker script ([core/ld_ram.lds](file:///home/julie/Desktop/STM32_bare_metal_project/core/ld_ram.lds)) organizing Flash, SRAM1, and SRAM2.
  - Handcrafted assembly startup routine ([core/crt0.s](file:///home/julie/Desktop/STM32_bare_metal_project/core/crt0.s)).
  - Relocates `.vector`, `.text`, and `.data` sections from Flash (LMA) to high-speed zero-wait-state SRAM1 (VMA) during boot.
  - Clears the `.bss` section at startup.
- **Dynamic Vector Table Relocation**: Vector table loaded into RAM and registered via the Cortex-M4 Vector Table Offset Register (`SCB->VTOR`), with safe `weak` default exception handlers that disable interrupts (`cpsid i`) and halt.
- **80 MHz Clock Tree**: System clock powered by MSI locked to the 32.768 kHz LSE external crystal oscillator (`MSIPLLEN`), multiplied by the main PLL, with Flash controller latency set to 4 wait states.
- **8x8 RGB LED Matrix (DM163 Controller)**:
  - Bit-banged high-speed serial protocol (SCK, SDA, LAT, RST, SB).
  - Dual bank operation: **Bank 0** (6-bit dot correction / global brightness control) and **Bank 1** (8-bit grayscale PWM per color channel).
  - Multiplexed row scanning (ROW0 to ROW7) with anti-ghosting blanking sequences.
- **Timer-Driven Refresh**:
  - TIM2 configured with a 1 µs timebase to periodically trigger row multiplexing at ~60 Hz full-frame refresh rate.
  - Strict NVIC interrupt prioritization: USART1 (priority 0) has higher priority than TIM2 (priority 1) to ensure zero frame loss during high-speed UART image streaming.
- **Real-Time Image Reception via UART**:
  - USART1 RX interrupt detects `0xFF` frame header synchronization bytes and parses 192-byte RGB image payloads into an internal double buffer.
- **Embedded Binary Assets**:
  - Raw binary image data ([image.raw](file:///home/julie/Desktop/STM32_bare_metal_project/image.raw)) linked directly into the ELF `.rodata` section via `objcopy`.

---

## 🛠 Target Hardware

- **Microcontroller**: STMicroelectronics **STM32L475VGT6**
  - ARM 32-bit Cortex-M4 with hardware Floating Point Unit (FPU)
  - Operating Frequency: **80 MHz**
  - Flash Memory: 1 MB
  - SRAM: 96 KB (SRAM1) + 32 KB (SRAM2)
- **Development Board**: **B-L475E-IOT01A** (STM32L4 Discovery kit for IoT node)
- **Peripheral Pinout**:

| Peripheral / Signal | Pin(s) | Description |
| :--- | :--- | :--- |
| **Green LED** | `PB14` | User status LED (Push-Pull Output) |
| **Bicolor LED (Yellow/Blue)** | `PC9` | Status LED driven via Push-Pull / Tri-state switching |
| **User Push Button** | `PC13` | Active-low push button triggering `EXTI13` |
| **USART1 (Virtual COM Port)**| `PB6` (TX), `PB7` (RX) | Serial link (AF7, configured at 38400 or 115200 baud) |
| **DM163 Control Bus** | `PC5` (SB), `PC4` (LAT), `PC3` (RST), `PB1` (SCK), `PA4` (SDA) | High-speed shift register control lines |
| **Matrix Row Cathodes** | `PB2`, `PA15`, `PA2`, `PA7`, `PA6`, `PA5`, `PB0`, `PA3` | Line select drivers `ROW0` through `ROW7` |

---

## 🧠 Architecture & Boot Sequence

### Memory Layout (`ld_ram.lds`)

The memory space defined in [core/ld_ram.lds](file:///home/julie/Desktop/STM32_bare_metal_project/core/ld_ram.lds) partitions the STM32L475 memory map:

- **FLASH** (`0x08000000`, 1 MB, `rx`): Stores the startup bootloader code, read-only data (`.rodata`), and initial binary images of initialized sections (LMA).
- **SRAM1** (`0x20000000`, 96 KB, `wx`): Main execution space (VMA):
  - `.vector`: Interrupt vector table aligned to 512 bytes.
  - `.text`: Application machine code (copied from Flash).
  - `.data`: Initialized global and static variables (copied from Flash).
  - `.bss`: Uninitialized variables, zero-filled at boot.
- **SRAM2** (`0x10000000`, 32 KB, `wx`): Dedicated stack space. Initial stack pointer `_stack` is located at the top of SRAM2 (`0x10008000`).

### Assembly Startup Sequence (`crt0.s`)

Execution begins at the `_start` label in [core/crt0.s](file:///home/julie/Desktop/STM32_bare_metal_project/core/crt0.s):

```text
       Power-On Reset / System Reset
                     │
                     ▼
       Initialize Stack Pointer (SP = _stack)
                     │
                     ▼
  Copy .vector from FLASH to SRAM1 [_move_mem]
                     │
                     ▼
   Copy .text from FLASH to SRAM1 [_move_mem]
                     │
                     ▼
   Copy .data from FLASH to SRAM1 [_move_mem]
                     │
                     ▼
       Zero-fill .bss Section [init_bss]
                     │
                     ▼
            Branch to main()
```

### Interrupt Vector Table & VTOR Relocation (`irq.c`)

The vector table `vector_table` defined in [irq.c](file:///home/julie/Desktop/STM32_bare_metal_project/irq.c) contains:
- Initial Stack Pointer address (`_stack`)
- Reset handler entry point (`_start`)
- 14 Cortex-M4 internal system exceptions (NMI, HardFault, MemManage, BusFault, UsageFault, SVC, PendSV, SysTick)
- 82 external device interrupt vectors (WWDG, EXTI, TIM, I2C, SPI, USART, DMA, etc.)

All unused handlers are populated using the `MAKE_DEFAULT_HANDLER` macro with `weak` linkage. When `irq_init()` is called, the Cortex-M4 Vector Table Offset Register is updated:

```c
SCB->VTOR = (uint32_t)&vector_table;
```

---

## 📦 Modules & Peripheral Drivers

### 8x8 RGB LED Matrix Driver (`matrix.c`)

The onboard 8x8 RGB matrix uses a **DM163** constant-current LED driver (24 open-drain output channels: 8 red, 8 green, 8 blue).

- **Initialization Sequence**:
  - Configures control pins in High-Speed GPIO mode.
  - **Bank 0 Setup**: Sets `SB = 0` and shifts out 18 bytes of `0xFF` to set maximum 6-bit dot correction gain across all 24 channels. Latches the bank and switches back to `SB = 1`.
  - **Bank 1 Operation**: Used for active image rendering (8-bit grayscale PWM per color).
- **Row Multiplexing (`mat_set_row`)**:
  - The DM163 is a shift register: data for pixel 7 arrives first, down to pixel 0.
  - Sends 24 bytes (8 pixels × 3 channels: Blue, Green, Red).
  - Deactivates all rows (`deactivate_rows`) to eliminate ghosting.
  - Pulses `LAT` (latch register).
  - Activates the target row cathode (`activate_row`).

### Hardware Timer & Display Multiplexing (`timers.c`)

- Utilizes **TIM2** (32-bit general-purpose timer) on APB1.
- Prescaler is configured to `PSC = 79` so the timer ticks at **1 MHz** (1 µs per tick with an 80 MHz clock).
- Auto-reload register (`ARR`) sets the row multiplexing interval (`FREQ_MATRICE = 2083 µs`, yielding ~480 Hz row update rate, or ~60 Hz full-frame refresh rate).
- `TIM2_IRQHandler` sequentially refreshes row 0 to 7 from `trame_desiree`.

### UART Serial Driver & Streaming (`uart.c`)

- Configures **USART1** on pins `PB6` (TX) and `PB7` (RX) with Alternate Function 7 (`AF7`).
- Supported baud rates: 38400 or 115200 bps.
- Synchronous API: `uart_putchar`, `uart_getchar`, `uart_puts`, `uart_gets`.
- **Interrupt-Driven Frame Receiver (`USART1_IRQHandler`)**:
  - Triggered on RXNE (Read Data Register Not Empty).
  - Inspects arriving bytes: byte `0xFF` is the start-of-frame synchronization delimiter.
  - Subsequent 192 bytes are stored in `trame_buffer` (64 pixels × R, G, B).
  - When the 64th pixel is completed, `trame_buffer` is atomically copied to `trame_desiree` for immediate display.
  - Clears `ORECF` (Overrun Error) and `FECF` (Framing Error) flags to gracefully recover from bus glitches.

### User Button & External Interrupts (`buttons.c`)

- Monitors user push-button B1 connected to `PC13`.
- Enables `SYSCFG` clock and maps `PC13` to EXTI line 13.
- Configures falling-edge trigger detection (button press).
- `EXTI15_10_IRQHandler` clears the pending flag and toggles the green status LED (`PB14`).

### System Clocks & Flash Latency (`clocks.c`)

- Configures the RCC clock generator to bring the STM32L475 to its maximum rated frequency of **80 MHz**:
  1. Enables the Low-Speed External crystal oscillator (**LSE** at 32.768 kHz).
  2. Starts the Multi-Speed Internal oscillator (**MSI**) and enables PLL hardware calibration with LSE (`MSIPLLEN`).
  3. Configures Flash memory latency to **4 Wait States** (`FLASH_ACR_LATENCY_4WS`) with instruction/data caches and prefetch buffer enabled.
  4. Configures the main PLL:
     $$\text{SYSCLK} = \text{MSI}\,(4\,\text{MHz}) \times \frac{\text{PLLN}\,(40)}{\text{PLLM}\,(1) \times \text{PLLR}\,(2)} = 80\,\text{MHz}$$
  5. Switches SYSCLK to PLL and enables SYSCFG peripheral clock.

### Freestanding Memory Functions (`memfuncs.c`)

Because the firmware is compiled without standard library support (`-nostdlib`), essential memory routines are implemented in-house:
- `void *memset(void *str, int c, size_t n)`
- `void *memcpy(void *dest, const void *src, size_t n)`
- `void *memmove(void *dest, const void *src, size_t n)` (safe copy supporting overlapping buffers)
- `int memcmp(const void *s1, const void *s2, size_t n)`

---

## 📁 Project Directory Structure

```text
STM32_bare_metal_project/
├── CMSIS/                       # ARM CMSIS Core and STM32L4 MCU register definitions
│   ├── Device/ST/STM32L4xx/     # STM32L4 peripheral and register definitions
│   └── Include/                 # Cortex-M4 architecture header files
├── core/
│   ├── crt0.s                   # Assembly startup code (Reset Handler & section copying)
│   ├── init.c / init.h          # Zeroes the .bss memory section
│   ├── ld_ram.lds               # Custom GNU Linker script
│   └── stm32-4se.gdb            # GDB configuration and helper macros (split, flash, armex)
├── matrix_uart_frames/          # Pre-recorded binary image frames for the matrix
│   ├── one_frame.bin            # Single test image frame (193 bytes)
│   ├── many_frames.bin          # Sequence of test frames
│   └── final.bin                # Complete animation sequence
├── buttons.c / buttons.h        # User push-button driver and EXTI13 interrupt handler
├── clocks.c / clocks.h          # 80 MHz clock configuration, PLL, Flash 4WS
├── flash.jlink                  # SEGGER JLinkExe flash command script
├── image.raw                    # 8x8 raw RGB image binary linked into .rodata (192 bytes)
├── irq.c / irq.h                # Vector table, VTOR relocation, exception handlers
├── led.c / led.h                # User LEDs driver (Green on PB14, Bicolor on PC9)
├── main.c                       # Application main entry point and setup loop
├── Makefile                     # Build system automation
├── matrix.c / matrix.h          # DM163 RGB LED matrix controller driver
├── memfuncs.c / memfuncs.h      # Freestanding memset, memcpy, memmove, memcmp implementations
├── stty.sh                      # Host serial port configuration script
├── timers.c / timers.h          # TIM2 hardware timer driver for display multiplexing
└── uart.c / uart.h              # USART1 driver (polled and interrupt-driven RX)
```

---

## 🔧 Prerequisites & Toolchain Setup

### 1. GNU Arm Embedded Toolchain

Under **Ubuntu / Debian**:
```bash
sudo apt-get update
sudo apt-get install gcc-arm-none-eabi gdb-multiarch binutils-arm-none-eabi make
```

Under **Fedora / RHEL**:
```bash
sudo dnf install arm-none-eabi-gcc-cs arm-none-eabi-binutils-cs arm-none-eabi-gdb make
```

### 2. Flashing & Debugging Tools

The project uses the **SEGGER J-Link** toolchain (supported directly or by converting the onboard ST-LINK to J-Link):
- Download and install the [SEGGER J-Link Software & Documentation Pack](https://www.segger.com/downloads/jlink/).
- Ensure `JLinkExe` and `JLinkGDBServer` are available on your system `PATH`.

*(Optional)* Terminal emulator for UART inspection:
```bash
sudo apt-get install putty picocom
```

---

## 💻 Building & Flashing

### Compiling

To compile the entire bare-metal firmware and produce the `main.elf` binary:

```bash
make
```

To remove all generated object files, dependency files, and the output executable:

```bash
make clean
```

### Flashing Firmware

To flash the compiled ELF file to the microcontroller via J-Link:

```bash
make flash
```

This target automatically creates [flash.jlink](file:///home/julie/Desktop/STM32_bare_metal_project/flash.jlink) and invokes `JLinkExe` in SWD mode to reset the MCU, write the program, and start execution.

### Debugging with GDB & J-Link

The workflow uses two separate terminal sessions:

1. **Terminal 1 — Launch the J-Link GDB Server**:
   ```bash
   make connect
   ```
   *This command configures the host serial port via `stty.sh` and starts `JLinkGDBServer` targeting the STM32L475VG over SWD.*

2. **Terminal 2 — Launch the GDB Session**:
   ```bash
   make debug
   ```
   *This connects `arm-none-eabi-gdb` using the pre-configured [core/stm32-4se.gdb](file:///home/julie/Desktop/STM32_bare_metal_project/core/stm32-4se.gdb) script.*

#### Custom GDB Commands Defined in `stm32-4se.gdb`:
- `split`: Switches GDB to TUI layout with assembly disassembly, register view, and command window.
- `ssplit`: Switches GDB to TUI layout with C/assembly source code, register view, and command window.
- `flash`: Resets the target and re-flashes `main.elf` directly from the active GDB session.
- `armex`: Exception decoder. When trapped inside a **HardFault**, this macro dumps and decodes all stacked registers (`xPSR`, `PC`, `LR`, `R0`-`R3`, `R12`) and disassembles the exact faulting instruction.

### Serial Communication

To launch a PuTTY serial session configured for 38400 baud, 8N1:

```bash
make putty
```

Or connect with `picocom`:
```bash
picocom -b 38400 /dev/ttyACM0
```

---

## 🎨 UART Matrix Image Streaming Protocol

You can stream images and animations to the 8x8 matrix from your host PC over the USB Virtual COM Port (`/dev/ttyACM0`).

### Frame Structure (193 bytes total)

| Byte Index | Length | Value | Description |
| :---: | :---: | :---: | :--- |
| `0` | 1 byte | `0xFF` | Start-of-frame synchronization header |
| `1` | 1 byte | `0x00 - 0xFE` | Pixel 0: Red component (R) |
| `2` | 1 byte | `0x00 - 0xFE` | Pixel 0: Green component (G) |
| `3` | 1 byte | `0x00 - 0xFE` | Pixel 0: Blue component (B) |
| ... | ... | ... | ... |
| `190` | 1 byte | `0x00 - 0xFE` | Pixel 63: Red component (R) |
| `191` | 1 byte | `0x00 - 0xFE` | Pixel 63: Green component (G) |
| `192` | 1 byte | `0x00 - 0xFE` | Pixel 63: Blue component (B) |

> ⚠️ **Important**: The value `0xFF` is strictly reserved as the frame delimiter. Color intensities must range between `0x00` and `0xFE`.

### Sending Frames from the Host

To send sample frames included in the repository:

```bash
# 1. Configure the serial line (38400 baud, raw mode)
./stty.sh

# 2. Send a single frame
cat matrix_uart_frames/one_frame.bin > /dev/ttyACM0

# 3. Stream a continuous animation loop
while true; do cat matrix_uart_frames/final.bin > /dev/ttyACM0; done
```
