ENTRY(kernel_main)
MEMORY {
    ROM (rwx): ORIGIN = 0xffffffff80000000, LENGTH = 2047M
}
SECTIONS {
    . = 0xffffffff80000000;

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
