#include <stdint.h>

#include "xhc.h"
#include "usb.h"
#include "hid.h"
#include "xhc_trbs.h"

#include "../../kernel/debug.h"
#include "../../kernel/memory.h"
#include "../../kernel/pci.h"
#include "../../kernel/print.h"

#include "../../arch/x86/apic.h"
#include "../../arch/x86/asm.h"
#include "../../arch/x86/time.h"
#include "../../arch/x86/vmm.h"

static int xhc_reset_controller();
static int xhc_start_controller();

static void xhc_initialise_opp_regs();
static int xhc_initialise_dcbaa();
static void xhc_initialise_cmd_ring();
static void xhc_initialise_interrupts(void* pcie_base, pci_bar_info_t* bars);
static void xhc_initialise_event_ring();

static void xhc_parse_supported_protocal_cabability(volatile xhc_supported_protocol_capability_t* curr);
static int xhc_parse_ext_caps();

static bool xhc_advance_event_ring_tail(xhc_trb_ring_t* er);

static int xhc_reset_port(size_t port);
static int xhc_get_device_context(size_t port);
static int xhc_initialise_device(int port);
static int xhc_initialise_devices();

bool xhc_is_initialised = false;

static volatile void* xhc_base_addr = NULL;
static volatile xhc_caps_regs_t* xhc_cap_regs = NULL;
static volatile xhc_opp_regs_t* xhc_opp_regs = NULL;
static volatile xhc_runtime_regs_t* xhc_runtime_regs = NULL;
volatile xhc_db_t* xhc_doorbells = NULL;
static volatile xhc_port_regs_t* xhc_port_regs = NULL;

static paddr_t* xhc_dcbaa = NULL;
static __attribute__((aligned(PAGE_SIZE_4KB))) xhc_erst_entry_t xhc_erst;

static xhc_trb_ring_t cmd_ring = {NULL, XHC_CMD_RING_ENTRIES, .rcs = 1};
xhc_trb_ring_t event_ring = {NULL, XHC_EVENT_RING_ENTRIES, .rcs = 1};

xhc_port_info_t port_info[XHC_MAX_PORTS];

void __attribute__((interrupt, target("general-regs-only"))) xhc_interrupt_handler(isr_stack_frame_t* stack_frame) {
    size_t interrupter = 0;

    xhc_opp_regs->usbsts.eint = 1; // RW1C
    xhc_runtime_regs->irs[interrupter].iman.raw = 0x3;

    while (event_ring.buf[event_ring.tail].control.c == event_ring.rcs) {
        xhc_trb_t event = event_ring.buf[event_ring.tail++];
        if (event_ring.tail == event_ring.size) {
            event_ring.tail = 0;
            event_ring.rcs ^= 1;
        }

        switch (event.control.trb_type) {
            case XHC_TRB_TYPE_TRANSFER_EVENT:
                xhc_transfer_event_trb_t transfer_event = {event};
                if (transfer_event.slot_id != kb_slot || transfer_event.endpoint_id != kb_endpoint) break;

                xhc_normal_trb_t* transfer_ptr = get_vaddr(transfer_event.trb_pointer);
                usb_keyboard_boot_report_t* transfer = get_vaddr_mmio(transfer_ptr->data_buffer_paddr);

                usb_queue_keyboard_buf_trb();
                xhc_doorbells[kb_slot].db_target = kb_endpoint;

                usb_handle_keyboard_event(*transfer);
                break;
            default:
                kernel_log("USB: Unhandled event of type %d.", event.control.trb_type);
                break;
        }
    }

    // Advance ER dequeue pointer and clear EHB
    xhc_runtime_regs->irs[interrupter].erdp.raw = get_paddr((void*)&event_ring.buf[event_ring.tail]) | (xhc_erdp_t){.ehb = 1}.raw;

    x2apic_send_eoi();

    (void)stack_frame;
}

static int xhc_reset_controller() {
    xhc_opp_regs->usbcmd.rs = 0;
    spin_while_timeout_ms (!xhc_opp_regs->usbsts.hch, 100);
    error_if_timeout(return -1, "USB: Could not reset controller.");

    xhc_opp_regs->usbcmd.hcrst = 1;
    spin_while_timeout_ms (xhc_opp_regs->usbcmd.hcrst || xhc_opp_regs->usbsts.cnr, 100);
    error_if_timeout(return -1, "USB: Could not reset controller.");

    kernel_log("USB: xHC reset.");
    return 0;
}

static int xhc_start_controller() {
    xhc_opp_regs->usbcmd.rs = 1;
    xhc_opp_regs->usbcmd.inte = 1;

    spin_while_timeout_ms (xhc_opp_regs->usbsts.hch, 100);
    error_if_timeout(return -1, "USB: Could not start controller.");

    if (!QEMU) sleep_ms(100);

    kernel_log("USB: xHC started.");
    return 0;
}

static void xhc_initialise_opp_regs() {
    // Disable interrupts for now
    xhc_opp_regs->usbcmd.inte = 0;

    // Enable notifications of all types
    xhc_opp_regs->dnctrl.notification_enable = 0xffff;

    // Enable all available device slots
    xhc_opp_regs->config.maxslotsen = xhc_cap_regs->hcsparams1.maxslots;

    kernel_log("USB: xHC operational registers configured.");
}

static int xhc_initialise_dcbaa() {
    xhc_dcbaa = VMM_alloc_pages_mmio(1, PAGE_SIZE_4KB);
    paddr_t xhc_dcbaa_paddr = get_paddr_mmio(xhc_dcbaa);

    size_t xhc_scratchpad_bufs = (xhc_cap_regs->hcsparams2.max_scratchpad_bufs_hi << 5) + xhc_cap_regs->hcsparams2.max_scratchpad_bufs_lo;

    if (xhc_scratchpad_bufs) {
        paddr_t* xhc_scratchpad_array = VMM_alloc_pages_mmio(num_pages(xhc_scratchpad_bufs*sizeof(paddr_t)), PAGE_SIZE_4KB);
        paddr_t xhc_scratchpad_array_frame = get_paddr_mmio(xhc_scratchpad_array);

        for (size_t i = 0; i < xhc_scratchpad_bufs; i++) {
            xhc_scratchpad_array[i] = PMM_alloc_frames(1);
        }

        xhc_dcbaa[0] = xhc_scratchpad_array_frame;
    }

    xhc_opp_regs->dcbaap_lo = xhc_dcbaa_paddr & 0xffffffff;
    xhc_opp_regs->dcbaap_hi = xhc_dcbaa_paddr >> 32;

    kernel_log("USB: Initialised DCBAA at %x", xhc_dcbaa);
    return 0;
}

static void xhc_initialise_cmd_ring() {
    cmd_ring.buf = VMM_alloc_pages_mmio(1, PAGE_SIZE_4KB);
    memset((void*)cmd_ring.buf, 0, PAGE_SIZE_4KB);

    paddr_t cmd_ring_paddr = get_paddr_mmio((void*)cmd_ring.buf);

    // Set final slot in command ring to Link TRB pointing to start of command ring
    cmd_ring.buf[XHC_CMD_RING_ENTRIES - 1] = (xhc_link_trb_t){
        .ring_segment_pointer = cmd_ring_paddr,
        .trb_type = XHC_TRB_TYPE_LINK,
        .c = 1,
        .tc = 1,
    }.raw;

    xhc_crcr_t crcr = (xhc_crcr_t){
        .rcs = cmd_ring.rcs,
        .cmd_ring_ptr_lo = cmd_ring_paddr >> 6,
        .cmd_ring_ptr_hi = cmd_ring_paddr >> 32
    };

    xhc_opp_regs->crcr.raw[0] = crcr.raw[0];
    xhc_opp_regs->crcr.raw[1] = crcr.raw[1];

    kernel_log("USB: Initialised new command ring at %x", cmd_ring.buf);
}

static void xhc_initialise_interrupts(void* pcie_base, pci_bar_info_t* bars) {
    xhc_opp_regs->usbsts.eint = 1;

    // Clear all pending interrupts from BIOS
    for (int i = 0; i < xhc_cap_regs->hcsparams1.maxintrs; i++) {
        xhc_runtime_regs->irs[i].iman.ip = 1; // Write to clear
    }

    pci_addr_t pci_base = {pcie_base};
    msi_x_table_entry_t* msi_x_table = PCI_get_MSI_X_table(pci_base, bars);
    if (msi_x_table == NULL) {
        PCI_install_MSI_interrupt(pci_base, XHC_VECTOR);

        kernel_log("USB: MSI interrupts initialised and pending interrupts cleared.");
        return;
    }

    x2apic_install_msi_x_interrupt(msi_x_table, XHC_VECTOR);

    kernel_log("USB: MSI-X interrupts initialised and pending interrupts cleared.");
}

static void xhc_initialise_event_ring() {
    event_ring.buf = VMM_alloc_pages_mmio(1, PAGE_SIZE_4KB);
    paddr_t event_ring_paddr = get_paddr_mmio((void*)event_ring.buf);
    memset((void*)event_ring.buf, 0, PAGE_SIZE_4KB);

    xhc_erst_entry_t* xhc_erst_mmio = get_vaddr_mmio(get_paddr_kernel((void*)&xhc_erst));
    VMM_map_region(get_paddr_kernel((void*)&xhc_erst), sizeof(xhc_erst_entry_t), VMM_MMIO_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat0 = 1, .pat1 = 1});
    *xhc_erst_mmio = (xhc_erst_entry_t){.segment_base_address = event_ring_paddr, .ring_segment_size = XHC_EVENT_RING_ENTRIES};

    // Order matters here; cannot initialise via designator
    xhc_runtime_regs->irs[0].erstsz = 1;
    xhc_runtime_regs->irs[0].erdp.raw = event_ring_paddr;
    xhc_runtime_regs->irs[0].erstba = get_paddr_kernel((void*)&xhc_erst);

    kernel_log("USB: xHC event ring initialised at %x", event_ring.buf);
}

static int xhc_legacy_handoff(xhc_usb_legacy_support_capability_t* curr) {
    if (curr->capability.hc_bios_owned_semaphore) {
        curr->capability.hc_os_owned_semaphore = 1;
    }

    spin_while_timeout_ms(curr->capability.hc_bios_owned_semaphore, 100);
    error_if_timeout(return -1, "USB: OS handoff timed out.");

    kernel_log("USB: OS handoff completed.");
    return 0;
}

static void xhc_parse_supported_protocal_cabability(volatile xhc_supported_protocol_capability_t* curr) {
    size_t start = curr->compatible_port_offset - 1;
    size_t end = start + curr->compatible_port_count - 1;

    kernel_log("USB: %d USB %d.%d ports identified (%d-%d)",
        curr->compatible_port_count, curr->major_revision, curr->minor_revision, start, end
    );

    for (size_t i = start; i <= end; i++) {
        port_info[i] = (xhc_port_info_t){
            .major_version = curr->major_revision,
            .minor_version = curr->minor_revision,
            .slot_type = curr->protocol_slot_type
        };
    }
}

static int xhc_parse_ext_caps() {
    kernel_log("USB: Parsing xHC extended capabilities...");

    if (xhc_cap_regs->hccparams1.xecp == 0) {
        kernel_log("USB: No extended capabilities found.");
        return 0;
    }

    volatile xhc_ext_cap_t* curr = (void*)xhc_base_addr + xhc_cap_regs->hccparams1.xecp * sizeof(uint32_t);
    while (curr) {
        switch (curr->capability_id) {
            case XHC_EXT_CAP_USB_LEGACY:
                xhc_legacy_handoff((void*)curr);
                break;
            case XHC_EXT_CAP_SUPPORTED_PROTOCOL:
                xhc_parse_supported_protocal_cabability((volatile void*)curr);
                break;
            default:
                kernel_log("USB: Unhandled extended capability with ID %d.", curr->capability_id);
                break;
        }

        if (!curr->next) break;
        curr = (void*)curr + curr->next * sizeof(uint32_t);
    }

    return 0;
}

static bool xhc_advance_event_ring_tail(xhc_trb_ring_t* er) {
    // er->tail == er->size - 1 is fine; event ring doesn't have a link TRB
    if (++er->tail == er->size) {
        er->tail = 0;
        er->rcs ^= 1;
    }

    xhc_runtime_regs->irs[er->ir].erdp = (xhc_erdp_t) {
        .event_ring_dequeue_pointer = get_paddr((void*)&er->buf[er->tail]) >> 4,
        .ehb = 1,
    };

    return er->buf[er->tail].control.c == er->rcs;
}

int xhc_poll_transfer_event(xhc_trb_ring_t* ring, xhc_command_completion_event_trb_t* ret) {
    spin_timeout_ms (1000) {
        volatile xhc_trb_t* curr = &ring->buf[ring->tail];
        if (curr->control.c != ring->rcs) continue;

        xhc_advance_event_ring_tail(ring);

        switch (curr->control.trb_type) {
            case XHC_TRB_TYPE_TRANSFER_EVENT:
                ret->raw = *curr;
                return 0;
            default:
                kernel_log("USB: Ignoring unhandled event of type %d.", curr->control.trb_type);
        }
    }

    return -1;
}

int xhc_poll_completion_event(xhc_trb_ring_t* ring, xhc_command_completion_event_trb_t* ret) {
    spin_timeout_ms (1000) {
        volatile xhc_trb_t* curr = &ring->buf[ring->tail];
        if (curr->control.c != ring->rcs) continue;

        xhc_advance_event_ring_tail(ring);

        switch (curr->control.trb_type) {
            case XHC_TRB_TYPE_COMMAND_COMPLETION_EVENT:
                ret->raw = *curr;
                return 0;
            default:
                kernel_log("USB: Ignoring unhandled event of type %d.", curr->control.trb_type);
        }
    }

    return -1;
}

xhc_command_completion_event_trb_t xhc_send_controller_command(xhc_trb_t* trb) {
    trb->control.c = cmd_ring.rcs;

    cmd_ring.buf[cmd_ring.tail++] = *trb;
    if (cmd_ring.tail == XHC_CMD_RING_ENTRIES - 1) {
        cmd_ring.rcs ^= 1;

        cmd_ring.buf[cmd_ring.tail].control.c ^= 1;
        cmd_ring.tail = 0;
    }

    xhc_doorbells[XHC_CMD_RING_DB] = (xhc_db_t){};

    kernel_log("USB: Sending xHC command (Opcode %d)", trb->control.trb_type);

    xhc_command_completion_event_trb_t completion;
    void* trb_addr = trb;
    void* comp_addr = &completion;
    errorif(xhc_poll_completion_event(&event_ring, &completion) == -1,
        return (xhc_command_completion_event_trb_t){},
        "USB: Command failed due to timeout.  Command TRB: %x %x",
        *(uint64_t*)trb_addr, *((uint64_t*)trb_addr + 1)
    );
    errorif(completion.completion_code != XHC_EVENT_CC_SUCCESS,
        return (xhc_command_completion_event_trb_t){},
        "USB: xHC command failed with completion code %d.  Command TRB: %x %x.  Completion Event TRB: %x %x",
        completion.completion_code, *(uint64_t*)trb_addr, *((uint64_t*)trb_addr + 1),*(uint64_t*)comp_addr, *((uint64_t*)comp_addr + 1)
    );

    return completion;
}

int xhc_enable_slot(size_t port) {
    xhc_enable_slot_command_trb_t trb = {
        .trb_type = XHC_TRB_TYPE_ENABLE_SLOT,
        .slot_type = port_info[port].slot_type
    };

    xhc_command_completion_event_trb_t completion = xhc_send_controller_command((void*)&trb);
    errorif(completion.completion_code != XHC_EVENT_CC_SUCCESS, return -1, "USB: Could not assign port %d.", port);
    port_info[port].slot = completion.slot_id;

    kernel_log("USB: Port %d assigned to slot %d.", port, completion.slot_id);
    return 0;
}

int xhc_address_device(size_t port, paddr_t input_ctx_paddr) {
    xhc_address_device_trb_t trb = {
        .input_ctx_ptr = input_ctx_paddr,
        .bsr = 0,
        .trb_type = XHC_TRB_TYPE_ADDRESS_DEVICE,
        .slot = port_info[port].slot
    };

    xhc_command_completion_event_trb_t completion = xhc_send_controller_command((void*)&trb);
    errorif(completion.completion_code != XHC_EVENT_CC_SUCCESS, return -1, "USB: Could not address port %d.", port);

    kernel_log("USB: Addressed device on port %d", port);
    return 0;
}

int xhc_configure_endpoint(size_t port, paddr_t input_ctx_paddr) {
    xhc_configure_endpoint_trb_t trb = {
        .input_ctx_ptr = input_ctx_paddr,
        .trb_type = XHC_TRB_TYPE_CONFIGURE_ENDPOINT,
        .slot_id = port_info[port].slot,
    };

    xhc_command_completion_event_trb_t completion = xhc_send_controller_command((void*)&trb);
    errorif(completion.completion_code != XHC_EVENT_CC_SUCCESS, return -1, "USB: Could not configure endpoint on port %d.", port);

    kernel_log("USB: Configured endpoint on port %d", port);
    return 0;
}

static int xhc_reset_port(size_t port) {
    // If necessary, power on port
    if (xhc_port_regs[port].portsc.pp == 0) {
        portsc_write(port, .pp = 1);
        kernel_log("USB: Powering on port %d.", port);
        sleep_ms(20);
    }

    // Clear any lingering status bits
    portsc_write(port, .pec = 1, .prc = 1, .wrc = 1);

    // Reset port.  If USB3 port, use warn reset procedure
    if (port_info[port].major_version == 3) {
        if (xhc_port_regs[port].portsc.ped == 1 && xhc_port_regs[port].portsc.pls == 0) return 0;
        portsc_write(port, .wpr = 1);
        kernel_log("USB: Warm resetting port %d.", port);
        spin_while_timeout_ms (xhc_port_regs[port].portsc.wrc == 0, 100);
        error_if_timeout(return -1, "USB: Could not warm reset port %d.", port);
    } else {
        portsc_write(port, .pr = 1);
        kernel_log("USB: Resetting port %d.", port);
        spin_while_timeout_ms (xhc_port_regs[port].portsc.prc == 0, 100);
        error_if_timeout(return -1, "USB: Could not reset port %d.", port);
        if (!QEMU) sleep_ms(10);
    }

    // Clear status
    portsc_write(port, .csc = 1, .pec = 1, .prc = 1, .wrc = 1);

    kernel_log("USB: Port %d reset.", port);
    return 0;
}

int xhc_allocate_transfer_ring(xhc_trb_ring_t* ret) {
    xhc_trb_t* transfer_ring_buf = VMM_alloc_pages_mmio(1, PAGE_SIZE_4KB);
    memset(transfer_ring_buf, 0, PAGE_SIZE_4KB);

    transfer_ring_buf[0] = (xhc_trb_t){.control.c = 1};

    // Set final slot in ring to Link TRB pointing to start of ring
    transfer_ring_buf[XHC_CMD_RING_ENTRIES - 1] = (xhc_link_trb_t){
        .ring_segment_pointer = get_paddr_mmio(transfer_ring_buf),
        .trb_type = XHC_TRB_TYPE_LINK,
        .c = 1,
        .tc = 1,
    }.raw;

    *ret = (xhc_trb_ring_t){(void*)transfer_ring_buf, XHC_TRANSFER_RING_ENTRIES, .rcs = 1};
    return 0;
}

static inline uint16_t xhci_speed_to_packet_size(uint8_t speed) {
    switch (speed) {
        case XHC_FULL_SPEED: return XHC_PACKET_SIZE_FULL_SPEED;
        case XHC_LOW_SPEED: return XHC_PACKET_SIZE_LOW_SPEED;
        case XHC_HIGH_SPEED: return XHC_PACKET_SIZE_HIGH_SPEED;
        case XHC_SUPER_SPEED: return XHC_PACKET_SIZE_SUPER_SPEED;
        case XHC_SUPER_SPEED_PLUS: return XHC_PACKET_SIZE_SUPER_SPEED_PLUS;
    }

    unreachable();
}

static int xhc_get_device_context(size_t port) {
    xhc_input_ctx_t* input_ctx = VMM_alloc_pages_mmio(num_pages(sizeof(xhc_input_ctx_t)), PAGE_SIZE_4KB);
    paddr_t input_ctx_paddr = get_paddr_mmio(input_ctx);
    memset(input_ctx, 0, sizeof(xhc_input_ctx_t));

    input_ctx->input_ctrl_ctx.add_ctx_flags = 0x3;
    input_ctx->slot_ctx = (xhc_slot_ctx_t){
        .speed = xhc_port_regs[port].portsc.port_speed, .ctx_entries = 1, .number_of_ports = 0, .root_hub_port_number = port + 1,
    };
    input_ctx->ep_ctxs[0] = (xhc_endpoint_ctx_t){
        .ep_state = 0, .error_count = 3, .ep_type = 4, .max_packet_size = xhci_speed_to_packet_size(input_ctx->slot_ctx.speed), .max_burst_size = 0,
        .dcs = 1, .tr_dequeue_paddr_hi = get_paddr_mmio((void*)port_info[port].transfer_ring.buf) >> 4, .average_trb_length = sizeof(xhc_trb_t),
    };

    xhc_output_ctx_t* output_ctx = VMM_alloc_pages_mmio(num_pages(sizeof(xhc_output_ctx_t)), PAGE_SIZE_4KB);
    paddr_t output_ctx_paddr = get_paddr_mmio(output_ctx);
    memset(output_ctx, 0, sizeof(xhc_output_ctx_t));
    xhc_dcbaa[port_info[port].slot] = output_ctx_paddr;

    port_info[port].input_ctx = input_ctx;
    port_info[port].dev_ctx = output_ctx;

    xhc_address_device(port, input_ctx_paddr);
    return 0;
}

static int xhc_initialise_device(int port) {
    // QEMU handles port events synchronously; if CCS is zero after controller start there's no device
    if (QEMU && xhc_port_regs[port].portsc.ccs == 0) return -1;

    spin_while_timeout_ms(xhc_port_regs[port].portsc.ccs == 0, 100);
    error_if_timeout(return -1, "No device on port %d.", port);

    if (xhc_port_regs[port].portsc.csc) portsc_write(port, .csc = 1); // RW1C

    kernel_log("USB: USB %d.%d device found on port %d.", port_info[port].major_version, port_info[port].minor_version, port);

    errorif(xhc_reset_port(port) == -1, return -1, "USB: Failed to reset port %d.");
    errorif(xhc_enable_slot(port) == -1, return -1, "USB: Failed to enable port %d.");
    errorif(xhc_allocate_transfer_ring(&port_info[port].transfer_ring) == -1, return -1, "USB: Failed to allocate transfer ring to port %d.");
    errorif(xhc_get_device_context(port) == -1, return -1, "USB: Failed to get device context of port %d.");
    errorif(usb_get_device_descriptor(port) == -1, return -1, "USB: Failed to get device descriptor of port %d.");
    errorif(usb_get_configuration_descriptors(port) == -1, return -1, "USB: Failed to get configuration descriptors of port %d.");
    errorif(usb_parse_device_descriptors(port) == -1, return -1, "USB: Failed to parse device descriptors of port %d.");

    return 0;
}

static int xhc_initialise_devices() {
    kernel_log("USB: Detecting connected devices...");

    for (size_t i = 0; i < xhc_cap_regs->hcsparams1.maxports; i++) {
        xhc_initialise_device(i);
    }

    kernel_log("USB: Found all connected devices.");
    return 0;
}

int xhc_initialise(void* pcie_base) {
    if (xhc_is_initialised) return 0;

    kernel_log("USB: Initialising xHC.");

    pci_bar_info_t xhc_base_bar = {.size = XHC_BAR_SIZE, .is_64bit = 1};
    PCI_map_device_bars(pcie_base, &xhc_base_bar, 1);
    void* base = get_vaddr_mmio(xhc_base_bar.base);

    xhc_base_addr = base;
    xhc_cap_regs = xhc_base_addr;
    xhc_opp_regs = xhc_base_addr + xhc_cap_regs->caplength;
    xhc_runtime_regs = xhc_base_addr + xhc_cap_regs->rtsoff;
    xhc_doorbells = xhc_base_addr + xhc_cap_regs->dboff;
    xhc_port_regs = (void*)xhc_opp_regs + XHC_PORT_REGS_OFFSET;

    errorif(xhc_reset_controller() == -1, return -1, "USB: Initialisation falied.");

    xhc_initialise_opp_regs();

    xhc_initialise_dcbaa();

    xhc_initialise_cmd_ring();

    xhc_initialise_event_ring();

    xhc_initialise_interrupts(pcie_base, &xhc_base_bar);

    xhc_parse_ext_caps();

    errorif(xhc_start_controller() == -1, return -1, "USB: Initialisation falied.");

    xhc_initialise_devices();

    xhc_runtime_regs->irs[0].iman.raw = 0x3;

    xhc_is_initialised = true;
    kernel_log("USB: xHC initialisation complete.");
    return 0;
}
