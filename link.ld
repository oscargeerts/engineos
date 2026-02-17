ENTRY(main)
MEMORY {
    RAM (rwx): ORIGIN = 0x0, LENGTH = 2M
    VGA_MEM (r): ORIGIN = 0xa0000, LENGTH = 128K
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

   .eh_frame ALIGN(0x1000): {
       _ehframe = .;
       *(.eh_frame)
   } > RAM

   .bss ALIGN(0x1000): {
       _bss = .;
       *(.bss)

        *(COMMON)
   } > RAM

   .video_memory 0xa0000 (NOLOAD): {
       . = . + 0x20000;
   } > VGA_MEM

    .lbss ALIGN(0x1000): {
       _lbss = .;
       *(.lbss)

        *(COMMON)
   } > RAM

   _end = .;
}
