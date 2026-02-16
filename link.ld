ENTRY(main)
MEMORY {
    ROM (rwx) : ORIGIN = 0x7e00, LENGTH = 2M
    VGA_MEM (rwx) : ORIGIN = 0xa0000, LENGTH = 64K
}
SECTIONS {
    . = 0x7e00;

    .text : AT(ADDR(.text) - 0x7e00) {
        build/arch/x86/kernel_entry.o
        build/arch/x86/idt.o
        _code = .;
        *(.text)
        *(.rodata*)
        . = ALIGN(4096);
    } > ROM

   .data : AT(ADDR(.data) - 0x7e00) {
        _data = .;
        *(.data)
        . = ALIGN(4096);
   } > ROM

   .eh_frame : AT(ADDR(.eh_frame) - 0x7e00) {
       _ehframe = .;
       *(.eh_frame)
        . = ALIGN(4096);
   } > ROM

   .bss : AT(ADDR(.bss) - 0x7e00) {
       _bss = .;
       *(.bss)

        *(COMMON)
       . = ALIGN(4096);
   } > ROM

   .vga_buf 0xa00000 : {
       *(.vga_buf)
   } > VGA_MEM

   _end = .;
}
