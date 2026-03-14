ENTRY(main)
MEMORY {
    ROM (rwx): ORIGIN = 0xffffffff80100000, LENGTH = 2047M
    /*BIOS_MEM (r): ORIGIN = 0xffffffff800a0000, LENGTH = 384K*/
}
SECTIONS {
    . = 0xffffffff80100000;

    .text : ALIGN(0x1000) {
        _code = .;
        *(.text)
        *(.rodata*)
    } > ROM

    .data : ALIGN(0x1000) {
        _data = .;
        *(.data)
    } > ROM

    .bss : ALIGN(0x1000) {
        _bss = .;
        *(.bss)

        *(COMMON)
    } > ROM

    .lbss : ALIGN(0x1000) {
        _lbss = .;
        *(.lbss)

        *(COMMON)
    } > ROM

    _end = .;
}
