ENTRY(main)
MEMORY {
    RAM (rwx): ORIGIN = 0x0, LENGTH = 16384M
    BIOS_MEM (r): ORIGIN = 0xa0000, LENGTH = 384K
}
SECTIONS {
    . = 0x7e00;

    .text (0x7e00): {
        build/arch/x86/kernel_entry.o(.text)
        _code = .;
        *(.text)
        *(.rodata*)
    } > RAM

   .data ALIGN(0x1000): {
        _data = .;
        *(.data)
   } > RAM

   .bios_reserved 0xa0000 (NOLOAD): {
       . = . + 0x60000;
   } > BIOS_MEM

   .bss ALIGN(0x1000): {
       _bss = .;
       *(.bss)

        *(COMMON)
   } > RAM

    .lbss ALIGN(0x1000): {
       _lbss = .;
       *(.lbss)

        *(COMMON)
   } > RAM

   _end = .;
}
