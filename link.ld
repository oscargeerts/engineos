ENTRY(kernel_main)

MEMORY {ROM (rwx): ORIGIN = 0xffffffff80000000, LENGTH = 2048M}

SECTIONS {
    . = 0xffffffff80000000;

    .text : ALIGN(0x1000) {
        _code = .;
        *(.text)
        *(.rodata*)
    } > ROM

    .device_keyboard : ALIGN(0x1000) {
        __device_keyboard_base = .;
        *(.device_keyboard)
        . = ALIGN(0x1000);
        __device_keyboard_limit = .;
    } > ROM

    .data : ALIGN(0x1000) {
        _data = .;
        *(.data)
    } > ROM

    .device_keyboard_data : ALIGN(0x1000) {
        __device_keyboard_data_base = .;
        *(.device_keyboard_data)
        . = ALIGN(0x1000);
        __device_keyboard_data_limit = .;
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
