#include <stdint.h>

#include "iommu.h"
#include "asm.h"
#include "acpi.h"
#include "vmm.h"

#include "../../kernel/macros.h"

static int vtd_parse_drhd(vtd_drhd_t* drhd);

static volatile vtd_regs_t* vtd_regs = NULL;

static int vtd_parse_drhd(vtd_drhd_t* drhd) {
    vtd_regs = get_vaddr_mmio(drhd->base);
    VMM_map_region(drhd->base, sizeof(vtd_regs_t), VMM_MMIO_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat0 = 1, .pat1 = 1, .xd = 1});

    vtd_dss_t* curr_dss = &drhd->dss_arr[0];
    void* drhd_end = (void*)drhd + drhd->length;
    for (int i = 0; (void*)curr_dss + curr_dss->length < drhd_end; i++) {
        curr_dss = &drhd->dss_arr[i];
        (void)curr_dss;
    }

    return 0;
}

int vtd_initialise(acpi_dmar_t* dmar) {
    kernel_log("IOMMU: Initialising...");

    void* start = (void*)(dmar + 1);
    void* end = (void*)dmar + dmar->hdr.length;
    for (dmar_entry_hdr_t* curr = start; (void*)curr < end; curr = (void*)curr + curr->length) {
        switch (curr->type) {
            case DMAR_TYPE_DRHD:
                vtd_parse_drhd((void*)curr);
                break;
            case DMAR_TYPE_RMRR:
            default:
                kernel_log("IOMMU: Unhandled DMAR entry of type %d", curr->type);
        }
    }

    vtd_regs->rtaddr.raw = PMM_alloc_frames(1);
    vtd_regs->gcmd.srtp = 1;
    spin_while(!vtd_regs->gsts.rtps);

    kernel_log("IOMMU: Initialised.");
    return 0;
}
