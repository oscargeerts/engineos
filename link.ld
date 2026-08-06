ENTRY(kernel_main)

MEMORY {
    LOWMEM (rx): ORIGIN = 0x0, LENGTH = 1M
    ROM (rx): ORIGIN = 0xffffffff80100000, LENGTH = 2047M
}

PHDRS {
    lowmem_code PT_LOAD;
    code PT_LOAD FLAGS(5);
    data PT_LOAD;
    noinit PT_NULL;
}

SECTIONS {
    . = 0x0;

    .text_lowmem : ALIGN(0x1000) {
        *(.text_lowmem)
    } > LOWMEM : lowmem_code

    .data_lowmem : ALIGN(0x1000) {
        *(.data_lowmem)
    } > LOWMEM : lowmem_code

    . = 0xffffffff80100000;

    .text : ALIGN(0x1000) {
        _code = .;
        *(.text)
        *(.rodata*)
    } > ROM : code

    dev_keyboard_text : ALIGN(0x1000) {
        *(dev_keyboard_text)
        . = ALIGN(0x1000);
    } > ROM : code

    dev_display_text : ALIGN(0x1000) {
        *(dev_display_text)
        . = ALIGN(0x1000);
    } > ROM : code

    dev_tty_text : ALIGN(0x1000) {
        *(dev_tty_text)
        . = ALIGN(0x1000);
    } > ROM : code

    dev_keyboard_rodata : ALIGN(0x1000) {
        *(dev_keyboard_rodata)
        . = ALIGN(0x1000);
    } > ROM : code

    dev_tty_rodata : ALIGN(0x1000) {
        *(dev_tty_rodata)
        . = ALIGN(0x1000);
    } > ROM : code

    .data : ALIGN(0x1000) {
        _data = .;
        *(.data)
    } > ROM : data

    dev_keyboard_data : ALIGN(0x1000) {
        *(dev_keyboard_data)
        . = ALIGN(0x1000);
    } > ROM : data

    dev_display_data : ALIGN(0x1000) {
        *(dev_display_data)
        . = ALIGN(0x1000);
    } > ROM : data

    dev_tty_data : ALIGN(0x1000) {
        *(dev_tty_data)
        . = ALIGN(0x1000);
    } > ROM : data

    .bss : ALIGN(0x1000) {
        _bss = .;
        *(.bss)

        *(COMMON)
    } > ROM : data

    dev_tty_bss ALIGN(0x1000) (NOLOAD) : {
        *(dev_tty_bss)
        . = ALIGN(0x1000);
    } > ROM : data

    .noinit ALIGN(0x1000) (NOLOAD) : {
        *(.noinit)
    } > ROM : noinit

    _end = .;
}
