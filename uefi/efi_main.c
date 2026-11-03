#include <efi.h>

#include <stddef.h>
#include <stdint.h>

#include "efi_main.h"
#include "efi_display.h"
#include "efi_elfload.h"
#include "efi_files.h"
#include "efi_macros.h"
#include "efi_memory.h"
#include "efi_print.h"

#include "../kernel/boot_info.h"

#include "../arch/x86/apic.h"

static inline __attribute__((always_inline)) void efi_set_control_registers();
static void efi_map_high_2gb();

static size_t TSC_get_frequency();

static void efi_disable_lapic_interrupts();

static efi_mmap_t efi_handoff();

static void efi_update_virtual_address_map(efi_mmap_t* mmap);

EFI_HANDLE image_handle;
EFI_SYSTEM_TABLE* system_table;

boot_info_t* boot_info = (void*)MAX_KERNEL_SPACE_PADDR;

size_t TSC_base;
size_t TSC_frequency;

char* bootloader_log = (char*)MAX_KERNEL_SPACE_PADDR;
size_t bootloader_log_idx;

EFI_STATUS efi_main(EFI_HANDLE i_handle, EFI_SYSTEM_TABLE *s_table) {
    efi_set_control_registers();

    TSC_base = TSC_read();
    TSC_frequency = TSC_get_frequency();

    image_handle = i_handle;
    system_table = s_table;

    EFI_STATUS status;
    status = system_table->BootServices->AllocatePages(AllocateMaxAddress, EfiRuntimeServicesData, 1, (paddr_t*)&bootloader_log);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePages failed with status = %x", status);
    memset(bootloader_log, 0, PAGE_SIZE_4KB);

    status = system_table->BootServices->AllocatePages(AllocateMaxAddress, EfiRuntimeServicesData, num_pages(sizeof(boot_info_t)), (paddr_t*)&boot_info);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePages failed with status = %x", status);

    boot_info->TSC_base = TSC_base;
    boot_info->TSC_frequency = TSC_frequency;

    uefi_log("UEFI: Initialised control registers, log buffer, and Boot TSC.");

    efi_disable_lapic_interrupts();

    EFI_FILE_HANDLE esp_root;
    efi_open_esp(&esp_root);

    boot_info->system_table = system_table;
    boot_info->kernel = efi_read_esp_file(esp_root, L"\\engineos\\kernel.elf", &boot_info->kernel_size);
    boot_info->tls_phdr = elf_load_kernel_tls(boot_info->kernel);
    boot_info->bootloader_log = bootloader_log;
    boot_info->display_edid = efi_get_display_edid(&boot_info->display_edid_size);
    boot_info->gop_mode = efi_get_gop_mode(boot_info->display_edid);

    boot_info->memory_map = efi_handoff();

    //efi_update_virtual_address_map(&boot_info->memory_map);

    efi_map_high_2gb();

    void* kernel_entry = elf_load_kernel(boot_info->kernel, &boot_info->kernel_loaded_size);

    __asm__ volatile(
        "jmp rax;"
        :: "D"(boot_info), "a"(kernel_entry)
    );

    unreachable();
}

static inline __attribute__((always_inline)) void efi_set_control_registers() {
    __asm__ volatile(
        "cli;"

        // Enable PGE, FSGSBASE, PCID, and SSE/AVX exceptions
        "mov rax, cr4;"
        "or eax, 0x70080;"
        "mov cr4, rax;"

        // Enable System Call Extensions
        "mov ecx, 0xc0000080;"
        "rdmsr;"
        "or al, 0x1;"
        "wrmsr;"

        // Set PAT[6] to specify write combining
        "mov ecx, 0x277;"
        "rdmsr;"
        "and edx, 0xff00ffff;"
        "or edx, 0x00010000;"
        "wrmsr;"

        // Enable SSE and AVX
        "xor ecx, ecx;"
        "xgetbv;"
        "or al, 6;"
        "xsetbv;"
    );
}

static void efi_map_high_2gb() {
    static __attribute__((aligned(FRAME_SIZE))) pt_entry_t pml4t[PT_ENTRIES];
    static __attribute__((aligned(FRAME_SIZE))) pt_entry_t high_mem_pdpt[PT_ENTRIES];

    high_mem_pdpt[PT_ENTRIES - 2] = (pt_entry_t){.p = 1, .rw = 1, .ps = 1, .addr = (0) >> 12};
    high_mem_pdpt[PT_ENTRIES - 1] = (pt_entry_t){.p = 1, .rw = 1, .ps = 1, .addr = (PAGE_SIZE_1GB) >> 12};

    pt_entry_t* uefi_pml4t = (void*)get_cr3();

    // We can't place the PDPT at uefi_pml4t[511] as UEFI places its PML4T in read-only pages.
    memmove(pml4t, uefi_pml4t, sizeof(pml4t));
    pml4t[PT_ENTRIES - 1] = (pt_entry_t){.p = 1, .rw = 1, .addr = (size_t)high_mem_pdpt >> 12};

    set_cr3((paddr_t)pml4t);
}

static size_t TSC_get_frequency() {
#if QEMU
    size_t freq = MSR_read(HV_X64_MSR_TSC_FREQUENCY);
#else
    size_t freq = cpuid(CPUID_CLOCK_FREQUENCY, 0, eax) * 1000000;
#endif
    return freq ? freq : 1;
}

static void efi_disable_lapic_interrupts() {
    MSR_write(MSR_LAPIC_BASE, MSR_read(MSR_LAPIC_BASE) | X2APIC_ENABLED);

    x2apic_write(tpr, 0);
    x2apic_write(sivr, ((lapic_sivr_t){.spurious_vector = SPURIOUS_VECTOR, .apic_enable = 1}.raw));
    x2apic_write(lvt_lint0, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_lint1, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_timer, ((lapic_lvt_timer_t){.mask = 1}.raw));

    uefi_log("UEFI: Disabled local APIC interrupts.");
}

static efi_mmap_t efi_handoff() {
    EFI_STATUS status;

    size_t mmap_size = 0, map_key = 0;
    uint64_t descriptor_size = 0;
    uint32_t descriptor_version = 0;
    status = system_table->BootServices->GetMemoryMap(&mmap_size, NULL, &map_key, &descriptor_size, &descriptor_version);
    panicif(status != EFI_BUFFER_TOO_SMALL, "UEFI: Fatal: GetMemoryMap failed with status = %x", status);

    EFI_MEMORY_DESCRIPTOR* mmap_entries;
    status = system_table->BootServices->AllocatePages(AllocateAnyPages, EfiRuntimeServicesData, num_pages(2*mmap_size), (paddr_t*)&mmap_entries);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePool failed with status = %x", status);

    status = system_table->BootServices->GetMemoryMap(&mmap_size, mmap_entries, &map_key, &descriptor_size, &descriptor_version);
    panicif(EFI_ERROR(status), "UEFI: Fatal: GetMemoryMap failed with status = %x", status);

    //status = system_table->BootServices->ExitBootServices(system_table, map_key);
    //panicif(EFI_ERROR(status), "UEFI: Fatal: ExitBootServices failed with status = %x", status);

#if QEMU
    uefi_log("UEFI: Exited boot services.");
#endif

    return (efi_mmap_t){
        .entries = mmap_entries,
        .num_entries = mmap_size / descriptor_size,
        .descriptor_size = descriptor_size,
        .descriptor_version = descriptor_version
    };
}

static void efi_update_virtual_address_map(efi_mmap_t* mmap) {
    size_t num_new_entries = 0;
    for (size_t i = 0; i < mmap->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)mmap->entries + i * mmap->descriptor_size;
        EFI_MEMORY_DESCRIPTOR* new_entry = (void*)mmap->entries + num_new_entries * mmap->descriptor_size;

        if (!(curr_entry->Attribute & EFI_MEMORY_RUNTIME)) continue;

        // Found runtime memory region; copy to buffer and update virtual address
        *new_entry = *curr_entry;
        new_entry->VirtualStart = (size_t)new_entry->PhysicalStart | VMM_PHYS_MEM_BASE;
        num_new_entries++;
    }

    EFI_STATUS status = system_table->RuntimeServices->SetVirtualAddressMap(
        num_new_entries * mmap->descriptor_size,
        mmap->descriptor_size,
        mmap->descriptor_version,
        mmap->entries
    );
    panicif(EFI_ERROR(status), "VMM: Error: SetVirtualAddressMap failed with status %x", status);

#if QEMU
    uefi_log("UEFI: Updated virtual address map.");
#endif
}
