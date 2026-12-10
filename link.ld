ENTRY(kernel_main)

MEMORY {
    LOWMEM (rx): ORIGIN = 0x0, LENGTH = 20K
    ROM (rx): ORIGIN = 0xffffffff80100000, LENGTH = 2097132K
}

PHDRS {
    lowmem_code PT_LOAD FLAGS(5);
    code PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
    tls PT_TLS;
    bss PT_LOAD FLAGS(6);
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

    . = 0xffffffff80005000;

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

    .tdata : ALIGN(0x1000) {
        *(.tdata)
        . = ALIGN(0x1000);
    } > ROM : tls : data

    .tbss : ALIGN(0x1000) {
        *(.tbss)
        . = ALIGN(0x1000);
    } > ROM : tls : data

    .bss : ALIGN(0x1000) {
        _bss = .;
        *(.bss)

        *(COMMON)
    } > ROM : bss

    dev_tty_bss ALIGN(0x1000) : {
        *(dev_tty_bss)
        . = ALIGN(0x1000);
    } > ROM : bss

    .noinit ALIGN(0x1000) (NOLOAD) : {
        *(.noinit)
    } > ROM : noinit

    _end = .;
}
