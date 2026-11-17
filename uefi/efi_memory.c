#include <stddef.h>
#include <stdint.h>

#include "efi_memory.h"
#include "efi_macros.h"
#include "efi_print.h"

#include "../kernel/config.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/vmm.h"

extern EFI_SYSTEM_TABLE* system_table;

void* memset(void* s, int c, size_t n){
    __asm__ volatile(
        "rep stosb;"
        : "=D"(s), "=c"(n)
        : "0"(s), "a"(c), "1"(n)
        : "memory"
    );

    return s;
}

void* memmove(void* dst, const void* src, size_t n) {
    if ((size_t)src > (size_t)dst) {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
        }
    } else {
        for (size_t i = n; i > 0; i--) {
            ((uint8_t*)dst)[i-1] = ((uint8_t*)src)[i-1];
        }
    }

    return dst;
}

void* memcpy(void* restrict dst, const void* restrict src, size_t n) {
    __asm__ volatile(
        "rep movsb;"
        : "=D"(dst), "=S"(src), "=c"(n)
        : "0"(dst), "1"(src), "2"(n)
        : "memory"
    );

    return dst;
}

void efi_map_high_2gb() {
    static __attribute__((aligned(FRAME_SIZE))) pt_entry_t pml4t[PT_ENTRIES];
    static __attribute__((aligned(FRAME_SIZE))) pt_entry_t high_mem_pdpt[PT_ENTRIES];

    high_mem_pdpt[PT_ENTRIES - 2] = (pt_entry_t){.p = 1, .rw = 1, .ps = 1, .addr = 0};
    high_mem_pdpt[PT_ENTRIES - 1] = (pt_entry_t){.p = 1, .rw = 1, .ps = 1, .addr = PAGE_SIZE_1GB >> 12};

    pt_entry_t* uefi_pml4t = (void*)get_reg(cr3);

    // We can't place the PDPT at uefi_pml4t[511] as UEFI places its PML4T in read-only pages.
    memmove(pml4t, uefi_pml4t, sizeof(pml4t));
    pml4t[PT_ENTRIES - 1] = (pt_entry_t){.p = 1, .rw = 1, .addr = (size_t)high_mem_pdpt >> 12};

    set_reg(cr3, pml4t);
}

efi_mmap_t efi_handoff() {
    EFI_STATUS status;

    size_t mmap_size = 0, map_key = 0;
    uint64_t descriptor_size = 0;
    uint32_t descriptor_version = 0;
    status = system_table->BootServices->GetMemoryMap(&mmap_size, NULL, &map_key, &descriptor_size, &descriptor_version);
    panicif(status != EFI_BUFFER_TOO_SMALL, "UEFI: Fatal: GetMemoryMap failed with status = %x", status);

    EFI_MEMORY_DESCRIPTOR* mmap_entries;
    mmap_size *= 2;
    status = system_table->BootServices->AllocatePages(AllocateAnyPages, EfiRuntimeServicesData, num_pages(mmap_size), (paddr_t*)&mmap_entries);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePool failed with status = %x", status);

    status = system_table->BootServices->GetMemoryMap(&mmap_size, mmap_entries, &map_key, &descriptor_size, &descriptor_version);
    panicif(EFI_ERROR(status), "UEFI: Fatal: GetMemoryMap failed with status = %x", status);

#if ENABLE_EXITBOOTSERVICES
    status = system_table->BootServices->ExitBootServices(system_table, map_key);
    panicif(EFI_ERROR(status), "UEFI: Fatal: ExitBootServices failed with status = %x", status);
#endif

    return (efi_mmap_t){
        .entries = mmap_entries,
        .num_entries = mmap_size / descriptor_size,
        .descriptor_size = descriptor_size,
        .descriptor_version = descriptor_version
    };
}

void efi_update_virtual_address_map(efi_mmap_t* mmap) {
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
    panicif(EFI_ERROR(status), "UEFI: Error: SetVirtualAddressMap failed with status %x", status);

#if ENABLE_SERIAL_LOGGING
    uefi_log("UEFI: Updated virtual address map.");
#endif
}
