#include <stdint.h>

#include "iommu.h"
#include "asm.h"
#include "acpi.h"
#include "vmm.h"

#include "../../kernel/macros.h"

static volatile vtd_regs_t* vtd_regs = NULL;

int vtd_initialise(acpi_dmar_t* dmar) {
    kernel_log("IOMMU: Initialising...");

    vtd_drhd_t* curr;
    void* end = (void*)dmar + dmar->hdr.length;
    for (curr = (void*)(dmar + 1); (void*)curr < end; curr = (void*)curr + curr->length) {
        kernel_log("%x %d %d %d", curr->base, curr->type, curr->length, curr->segment_number);

        vtd_regs = get_vaddr_mmio(curr->base);
        VMM_map_region(curr->base, sizeof(vtd_regs_t), VMM_MMIO_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat0 = 1, .pat1 = 1});

        vtd_dss_t* curr_dss = &curr->dss_arr[0];
        void* curr_end = (void*)curr + curr->length;
        for (int i = 0; (void*)curr_dss + curr_dss->length < curr_end; i++) {
            curr_dss = &curr->dss_arr[i];

            kernel_log("%d %d %d %d %d %d", curr_dss->type, curr_dss->length, curr_dss->enumeration_id,
                    curr_dss->start_bus_num, curr_dss->path_dev, curr_dss->path_func);
        }
    }

    vtd_regs->rtaddr.raw = PMM_alloc_frames(1);
    vtd_regs->gcmd.srtp = 1;
    spin_while(!vtd_regs->gsts.rtps);

    kernel_log("IOMMU: Initialised.");
    return 0;
}
