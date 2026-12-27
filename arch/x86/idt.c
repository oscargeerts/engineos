#include <stddef.h>

#include "idt.h"
#include "asm.h"
#include "cpu_info.h"
#include "apic.h"
#include "gdt.h"
#include "vmm.h"

#include "../../kernel/kernel.h"
#include "../../kernel/macros.h"
#include "../../kernel/panic.h"
#include "../../kernel/sched.h"

#include "../../drivers/ps2.h"
#include "../../drivers/usb/xhc.h"

static void __attribute__((noreturn)) AP_die(isr_stack_frame_t* frame);
static void ignore_spurious(isr_stack_frame_t* frame);

isr_stub_t ISR_dispatch_table[IDT_MAX_INTERRUPTS] = {
    [PF_VECTOR] = {PF_handler},
    [TIMER_VECTOR] = {timer_interrupt_handler},
    [XHC_VECTOR] = {xhc_interrupt_handler},
    [AP_DIE_VECTOR] = {AP_die},
    [SPURIOUS_VECTOR] = {ignore_spurious}
};

static __attribute__((aligned(IDT_ALIGNMENT))) idt_entry_t idt[IDT_MAX_INTERRUPTS];

void IDT_set_ISR(isr_stub_t handler, size_t vector, size_t ist) {
    isr_offset_t offset = (isr_offset_t)handler.raw;

    idt[vector] = (idt_entry_t){
        .segment_selector = GDT_KERNEL_CS_SEGMENT,
        .ist = ist,
        .gate_type = INTERRUPT_GATE,
        .p = 1,

        .offset_low = offset.low,
        .offset_mid = offset.mid,
        .offset_high = offset.high
    };
}

void IDT_initialise() {
    bsp_log("IDT: Initialising...");

    // Mask all legacy PIC interrupts
    outb(PIC1_COMMAND, 0xff);
    outb(PIC2_COMMAND, 0xff);

    for (size_t v = 0; v < IDT_MAX_INTERRUPTS; v++) {
        uint8_t ist = 0;
        if (v == NMI_VECTOR) ist = 1;
        if (v == DF_VECTOR) ist = 2;
        if (v == GP_VECTOR) ist = 3;
        if (v == PF_VECTOR) ist = 4;
        if (v == MC_VECTOR) ist = 5;

        IDT_set_ISR(ISR_stub_table[v], v, ist);
    }

    idtr_t idtr = {sizeof(idt) - 1, idt};
    lidt(idtr);

    sti();

    bsp_log("IDT: Initialised.");
}

static void __attribute__((naked, used)) ISR_common() {
    __asm__ volatile(
        "push [rsp + 24];" // Construct stack frame for backtrace [rbp, rip]
        "push rbp;"
        "mov rbp, rsp;"

        "push rax;"
        "push rbx;"
        "push rcx;"
        "push rdx;"
        "push rsi;"
        "push rdi;"
        "push r8;"
        "push r9;"
        "push r10;"
        "push r11;"
        "push r12;"
        "push r13;"
        "push r14;"
        "push r15;"

        "lea rbx, [rsp + 120];"
        "lea rdi, [rbx + 32];"  // Stack frame
        "mov rsi, [rbx + 24];"  // Error code
        "mov rdx, [rbx + 16];"  // Vector
        "mov rcx, [rbx + 8];"   // Name
        "call ISR_dispatch;"

        "pop r15;"
        "pop r14;"
        "pop r13;"
        "pop r12;"
        "pop r11;"
        "pop r10;"
        "pop r9;"
        "pop r8;"
        "pop rdi;"
        "pop rsi;"
        "pop rdx;"
        "pop rcx;"
        "pop rbx;"
        "pop rax;"

        "leave;"

        "add rsp, 32;"
        "iretq;"
    );
}

static void __attribute__((used)) ISR_dispatch(isr_stack_frame_t* stack_frame, uint64_t err, uint64_t vector, const char* name) {
    if (stack_frame->cs.rpl != 0) swapgs();
    cld();
    clac();

    if (ISR_dispatch_table[vector].raw == NULL) {
        elf_sym_t symbol;
        char* func_name = elf_find_symbol_name(&symbol, boot_info->kernel, stack_frame->rip);
        size_t offset = (size_t)stack_frame->rip - symbol.value;

        if (err == -1ull) panic("%s at %x (%s+%d)", name, stack_frame->rip, func_name, offset);
        else panic("%s at %x (%s+%d) with error code %x", name, stack_frame->rip, func_name, offset, err);
    }

    if (err == -1ull) ISR_dispatch_table[vector].isr_no_err(stack_frame);
    else ISR_dispatch_table[vector].isr(stack_frame, err);

    if (stack_frame->cs.rpl != 0) swapgs();
}

#define ISR_stub(vector, name) \
static void __attribute__((naked, used)) ISR_stub##vector() { \
    __asm__ volatile( \
        "push %0;" \
        "push %1;" \
        "jmp ISR_common" \
        :: "i"(vector), "i"(name) \
    ); \
} _Static_assert(1)

#define ISR_stub_no_error_code(vector, name) \
static void __attribute__((naked, used)) ISR_stub##vector() { \
    __asm__ volatile( \
        "push -1;" \
        "push %0;" \
        "push %1;" \
        "jmp ISR_common" \
        :: "i"(vector), "i"(name) \
    ); \
} _Static_assert(1)

#define IRQ_ISR_stub(vector, name) \
static void __attribute__((naked, used)) IRQ_ISR_stub##vector() { \
    __asm__ volatile( \
        "push -1;" \
        "push %0;" \
        "push %1;" \
        "jmp ISR_common" \
        :: "i"(vector), "i"(name) \
    ); \
} _Static_assert(1)

ISR_stub_no_error_code(0, "Division error");
ISR_stub_no_error_code(1, "Debug interrupt");
ISR_stub_no_error_code(2, "Non-maskable Interrupt");
ISR_stub_no_error_code(3, "Breakpoint");
ISR_stub_no_error_code(4, "Overflow");
ISR_stub_no_error_code(5, "Bound range exceeded");
ISR_stub_no_error_code(6, "Invalid opcode");
ISR_stub_no_error_code(7, "Device not available");
ISR_stub(8, "Double fault");
ISR_stub_no_error_code(9, "Coprocessor segment overrun");
ISR_stub(10, "Invalid TSS");
ISR_stub(11, "Segment not present");
ISR_stub(12, "Stack-segment fault");
ISR_stub(13, "General protection fault");
ISR_stub(14, "Page fault");
ISR_stub_no_error_code(15, "Reserved interrupt (??)");
ISR_stub_no_error_code(16, "x86 floating-point exception");
ISR_stub(17, "Alignment check");
ISR_stub_no_error_code(18, "Machine check");
ISR_stub_no_error_code(19, "SIMD floating-point exception");
ISR_stub_no_error_code(20, "Virtualization exception");
ISR_stub_no_error_code(21, "Control protection exception");
ISR_stub_no_error_code(22, "Reserved interrupt (??)");
ISR_stub_no_error_code(23, "Reserved interrupt (??)");
ISR_stub_no_error_code(24, "Reserved interrupt (??)");
ISR_stub_no_error_code(25, "Reserved interrupt (??)");
ISR_stub_no_error_code(26, "Reserved interrupt (??)");
ISR_stub_no_error_code(27, "Reserved interrupt (??)");
ISR_stub_no_error_code(28, "Hypervisor injection exception");
ISR_stub_no_error_code(29, "VMM communication exception");
ISR_stub(30, "Security exception");
ISR_stub_no_error_code(31, "Reserved interrupt (??)");

IRQ_ISR_stub(0, "PIT");
IRQ_ISR_stub(1, "PS2 Keyboard");
IRQ_ISR_stub(2, "Cascade line (??)");
IRQ_ISR_stub(3, "COM2");
IRQ_ISR_stub(4, "COM1");
IRQ_ISR_stub(5, "LPT2");
IRQ_ISR_stub(6, "Floppy disk");
IRQ_ISR_stub(7, "LPT1 / Spurious IRQ");
IRQ_ISR_stub(8, "CMOS real-time clock");
IRQ_ISR_stub(9, "Free (Peripherals/Legacy SCSI/NIC) (??)");
IRQ_ISR_stub(10, "Free (Peripherals/Legacy SCSI/NIC) (??)");
IRQ_ISR_stub(11, "Free (Peripherals/Legacy SCSI/NIC) (??)");
IRQ_ISR_stub(12, "PS2 mouse");
IRQ_ISR_stub(13, "FPU / Coprocessor / Inter-processor");
IRQ_ISR_stub(14, "Primary ATA hard disk");
IRQ_ISR_stub(15, "Secondary ATA hard disk");

IRQ_ISR_stub(TIMER_VECTOR, "Local APIC timer");
IRQ_ISR_stub(XHC_VECTOR, "xHC interrupt");
IRQ_ISR_stub(AP_DIE_VECTOR, "AP die");
IRQ_ISR_stub(SPURIOUS_VECTOR, "Spurious interrupt");

static void __attribute__((noreturn)) AP_die(isr_stack_frame_t* frame) {
    (void)frame;
    die();
}

static void ignore_spurious(isr_stack_frame_t* frame) {
    (void)frame;
    return;
}

isr_stub_t ISR_stub_table[IDT_MAX_INTERRUPTS] = {
    {ISR_stub0}, // Division error
    {ISR_stub1}, // Debug
    {ISR_stub2}, // Non-maskable Interrupt
    {ISR_stub3}, // Breakpoint
    {ISR_stub4}, // Overflow
    {ISR_stub5}, // Bound Range Exceeded
    {ISR_stub6}, // Invalid Opcode
    {ISR_stub7}, // Device Not Available
    {ISR_stub8}, // Double Fault
    {ISR_stub9}, // Coprocessor Segment Overrun
    {ISR_stub10}, // Invalid TSS
    {ISR_stub11}, // Segment Not Present
    {ISR_stub12}, // Stack-Segment Fault
    {ISR_stub13}, // General Protection Fault
    {ISR_stub14}, // Page fault
    {ISR_stub15}, // Reserved
    {ISR_stub16}, // x87 Floating-Point Exception
    {ISR_stub17}, // Alignment Check
    {ISR_stub18}, // Machine Check
    {ISR_stub19}, // SIMD Floating-Point Exception
    {ISR_stub20}, // Virtualization Exception
    {ISR_stub21}, // Control Protection Exception
    {ISR_stub22}, // Reserved
    {ISR_stub23}, // Reserved
    {ISR_stub24}, // Reserved
    {ISR_stub25}, // Reserved
    {ISR_stub26}, // Reserved
    {ISR_stub27}, // Reserved
    {ISR_stub28}, // Hypervisor Injection Exception
    {ISR_stub29}, // VMM Communication Exception
    {ISR_stub30}, // Security Exception
    {ISR_stub31}, // Reserved
    {IRQ_ISR_stub0}, // PIT
    {IRQ_ISR_stub2}, // Cascade line (never used)
    {IRQ_ISR_stub3}, // COM2
    {IRQ_ISR_stub4}, // COM1
    {IRQ_ISR_stub5}, // LPT2
    {IRQ_ISR_stub6}, // Floppy disk
    {IRQ_ISR_stub7}, // LPT1 / Spurious IRQ
    {IRQ_ISR_stub8}, // CMOS real-time clock
    {IRQ_ISR_stub9}, // Free (Peripherals/Legacy SCSI/NIC)
    {IRQ_ISR_stub10}, // Free (Peripherals/Legacy SCSI/NIC)
    {IRQ_ISR_stub11}, // Free (Peripherals/Legacy SCSI/NIC)
    {IRQ_ISR_stub12}, // PS2 mouse
    {IRQ_ISR_stub13}, // FPU / Coprocessor / Inter-processor
    {IRQ_ISR_stub14}, // Primary ATA Hard Disk
    {IRQ_ISR_stub15}, // Secondary ATA Hard Disk

    [TIMER_VECTOR] = {CONCAT_RAW(IRQ_ISR_stub, TIMER_VECTOR)},
    [XHC_VECTOR] = {CONCAT_RAW(IRQ_ISR_stub, XHC_VECTOR)},
    [AP_DIE_VECTOR] = {CONCAT_RAW(IRQ_ISR_stub, AP_DIE_VECTOR)},
    [SPURIOUS_VECTOR] = {CONCAT_RAW(IRQ_ISR_stub, SPURIOUS_VECTOR)}
};
