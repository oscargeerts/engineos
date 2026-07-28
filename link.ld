ENTRY(kernel_main)

MEMORY {
    LOWMEM (rx): ORIGIN = 0x0, LENGTH = 1M
    ROM (rx): ORIGIN = 0xffffffff80100000, LENGTH = 2047M
}

SECTIONS {
    . = 0x0;

    .text_lowmem : ALIGN(0x1000) {
        *(.text_lowmem)
    } > LOWMEM

    .data_lowmem : ALIGN(0x1000) {
        *(.data_lowmem)
    } > LOWMEM

    . = 0xffffffff80000000;

    .text : ALIGN(0x1000) {
        *(.text_lowmem)
        . = ALIGN(0x1000);
        *(.data_lowmem)
        . = ALIGN(0x1000);
        _code = .;
        *(.text)
        *(.rodata*)
    } > ROM

    dev_keyboard_text : ALIGN(0x1000) {
        *(dev_keyboard_text)
        . = ALIGN(0x1000);
    } > ROM

    dev_display_text : ALIGN(0x1000) {
        *(dev_display_text)
        . = ALIGN(0x1000);
    } > ROM

    dev_tty_text : ALIGN(0x1000) {
        *(dev_tty_text)
        . = ALIGN(0x1000);
    } > ROM

    dev_keyboard_rodata : ALIGN(0x1000) {
        *(dev_keyboard_rodata)
        . = ALIGN(0x1000);
    } > ROM

    dev_tty_rodata : ALIGN(0x1000) {
        *(dev_tty_rodata)
        . = ALIGN(0x1000);
    } > ROM

    .data : ALIGN(0x1000) {
        _data = .;
        *(.data)
    } > ROM

    dev_keyboard_data : ALIGN(0x1000) {
        *(dev_keyboard_data)
        . = ALIGN(0x1000);
    } > ROM

    dev_display_data : ALIGN(0x1000) {
        *(dev_display_data)
        . = ALIGN(0x1000);
    } > ROM

    dev_tty_data : ALIGN(0x1000) {
        *(dev_tty_data)
        . = ALIGN(0x1000);
    } > ROM

    .bss : ALIGN(0x1000) {
        _bss = .;
        *(.bss)

        *(COMMON)
    } > ROM

    dev_tty_bss ALIGN(0x1000) (NOLOAD) : {
        *(dev_tty_bss)
        . = ALIGN(0x1000);
    } > ROM

    .lbss : ALIGN(0x1000) {
        _lbss = .;
        *(.lbss)

        *(COMMON)
    } > ROM

    _end = .;
}
