#include <stdint.h>

#include "usb.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"

#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

static int xhc_reset_controller();
static int xhc_start_controller();

static void xhc_initialise_opp_regs();
static int xhc_initialise_dcbaa();
static void xhc_initialise_cmd_ring();
static void xhc_initialise_interrupts();
static void xhc_initialise_event_ring();

static void xhc_parse_supported_protocal_cabability(volatile xhc_supported_protocol_capability_t* curr);
static int xhc_parse_ext_caps();

static int xhc_reset_port(size_t port);
static int xhc_allocate_transfer_ring(xhc_trb_ring_t* ret);
static int xhc_get_device_context(size_t port);
static int usb_get_device_descriptor(int port);
static int usb_get_configuration_descriptors(int port);
static int usb_parse_device_descriptors(int port);
static int usb_initialise_keyboard(int port, usb_interface_descriptor_t* kb_intr);
static int xhc_initialise_devices();

static void xhc_eoi(uint16_t interrupter);

static void xhc_advance_ring_tail(xhc_trb_ring_t* ring);
static int xhc_poll_completion_event(xhc_trb_ring_t* ring, xhc_command_completion_event_trb_t* ret);
static xhc_command_completion_event_trb_t xhc_send_controller_command(xhc_trb_t* trb);
static int xhc_enable_slot(size_t port);
static int xhc_address_device(size_t port, paddr_t input_ctx_paddr);

bool xhc_is_initialised = false;

static volatile void* xhc_base_addr = NULL;
static volatile xhc_caps_regs_t* xhc_cap_regs = NULL;
static volatile xhc_opp_regs_t* xhc_opp_regs = NULL;
static volatile xhc_runtime_regs_t* xhc_runtime_regs = NULL;
static volatile xhc_db_t* xhc_doorbells = NULL;
static volatile xhc_port_regs_t* xhc_port_regs = NULL;

static paddr_t* xhc_dcbaa = NULL;
static __attribute__((aligned(PAGE_SIZE_4KB))) xhc_erst_entry_t xhc_erst;

static volatile __attribute__((aligned(PAGE_SIZE_4KB))) xhc_trb_t cmd_ring_buf[XHC_CMD_RING_SIZE];
static xhc_trb_ring_t cmd_ring = {NULL, XHC_CMD_RING_SIZE, .rcs = 1};

static volatile __attribute__((aligned(PAGE_SIZE_4KB))) xhc_trb_t event_ring_buf[XHC_CMD_RING_SIZE];
static xhc_trb_ring_t event_ring = {NULL, XHC_EVENT_RING_SIZE, .rcs = 1};

static xhc_port_info_t port_info[XHC_MAX_PORTS];

void xhc_interrupt_handler(isr_stack_frame_t stack_frame) {
    kernel_log("xhc interrupt");
    x2apic_send_eoi();
    xhc_eoi(0);
    shutdown();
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

    kernel_log("USB: xHC started.");
    return 0;
}

static void xhc_initialise_opp_regs() {
    // Disable interrupts for now
    xhc_opp_regs->usbsts.eint = 0;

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
    paddr_t cmd_ring_paddr = get_paddr_kernel((void*)cmd_ring_buf);
    VMM_map_region(cmd_ring_paddr, sizeof(cmd_ring_buf), VMM_MMIO_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat0 = 1, .pat1 = 1});
    cmd_ring.buf = get_vaddr_mmio(cmd_ring_paddr);

    // Set final slot in command ring to Link TRB pointing to start of command ring
    cmd_ring_buf[XHC_CMD_RING_SIZE - 1] = (xhc_link_trb_t){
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

    kernel_log("USB: Initialised new command ring at %x", cmd_ring_buf);
}

static void xhc_initialise_interrupts() {
    xhc_opp_regs->usbsts.eint = 1;

    // Clear all pending interrupts from BIOS
    for (int i = 0; i < xhc_cap_regs->hcsparams1.maxintrs; i++) {
        xhc_runtime_regs->irs[i].iman.ip = 1; // Write to clear
    }

    kernel_log("USB: Pending xHC interrupts cleared.");
}

static void xhc_initialise_event_ring() {
    paddr_t event_ring_paddr = get_paddr_kernel((void*)event_ring_buf);
    VMM_map_region(event_ring_paddr, sizeof(event_ring_buf), VMM_MMIO_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat0 = 1, .pat1 = 1});
    event_ring.buf = get_vaddr_mmio(event_ring_paddr);

    xhc_erst = (xhc_erst_entry_t){.segment_base_address = event_ring_paddr, .ring_segment_size = XHC_EVENT_RING_SIZE};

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

static int xhc_reset_port(size_t port) {
    // If necessary, power on port
    if (xhc_port_regs[port].portsc.pp == 0) {
        portsc_write(port, .pp = 1);
        kernel_log("USB: Powering on port %d.", port);
        spin_while_timeout_ms (xhc_port_regs[port].portsc.pp == 0, 100);
        error_if_timeout(return -1, "USB: Could not power on port %d", port);
    }

    // Clear any lingering status bits
    portsc_write(port, .csc = 1, .pec = 1, .prc = 1, .wrc = 1);

    // Reset port.  If USB3 port, use warn reset procedure
    if (port_info[port].major_version == 3) {
        portsc_write(port, .wpr = 1);
        kernel_log("USB: Warm resetting port %d.", port);
        spin_while_timeout_ms (xhc_port_regs[port].portsc.wrc == 0, 100);
        error_if_timeout(return -1, "USB: Could not warm reset port %d.", port);
    } else {
        portsc_write(port, .pr = 1);
        kernel_log("USB: Resetting port %d.", port);
        spin_while_timeout_ms (xhc_port_regs[port].portsc.prc == 0, 100);
        error_if_timeout(return -1, "USB: Could not reset port %d.", port);
    }

    // Clear status
    portsc_write(port, .csc = 1, .pec = 1, .prc = 1, .wrc = 1);

    kernel_log("USB: Port %d reset.", port);
    return 0;
}

static void xhc_eoi(uint16_t interrupter) {
    xhc_opp_regs->usbsts.eint = 1;
    xhc_runtime_regs->irs[interrupter].iman.ip = 0;
}

static void xhc_advance_ring_tail(xhc_trb_ring_t* ring) {
    if (++ring->tail == ring->size) {
        ring->tail = 0;
        ring->rcs ^= 1;
    }

    xhc_runtime_regs->irs[ring->ir].erdp = (xhc_erdp_t) {
        .event_ring_dequeue_pointer = get_paddr((void*)&ring->buf[ring->tail]) >> 4,
        .ehb = 1,
    };
}

static int xhc_poll_completion_event(xhc_trb_ring_t* ring, xhc_command_completion_event_trb_t* ret) {
    spin_timeout_ms (100) {
        volatile xhc_trb_t* curr = &ring->buf[ring->tail];
        if (curr->control.c != ring->rcs) continue;

        xhc_advance_ring_tail(ring);

        switch (curr->control.trb_type) {
            case XHC_TRB_TYPE_TRANSFER_EVENT:
                ret->raw = *curr;
                return 0;
            case XHC_TRB_TYPE_COMMAND_COMPLETION_EVENT:
                ret->raw = *curr;
                return 0;
            default:
                kernel_log("USB: Ignoring unhandled event of type %d.", curr->control.trb_type);
        }
    }

    return -1;
}

static xhc_command_completion_event_trb_t xhc_send_controller_command(xhc_trb_t* trb) {
    trb->control.c = cmd_ring.rcs;

    cmd_ring_buf[cmd_ring.tail++] = *trb;

    xhc_doorbells[XHC_CMD_RING_DB] = (xhc_db_t){};

    kernel_log("USB: Sending xHC command (Opcode %d)", trb->control.trb_type);

    xhc_command_completion_event_trb_t completion;
    void* trb_addr = trb;
    void* comp_addr = &completion;
    errorif(xhc_poll_completion_event(&event_ring, &completion) == -1,
        return (xhc_command_completion_event_trb_t){},
        "USB: Command failed due to timeout.\nUSB: Command TRB: %x %x",
        *(uint64_t*)trb_addr, *((uint64_t*)trb_addr + 1)
    );
    errorif(completion.completion_code != XHC_EVENT_CC_SUCCESS,
        return (xhc_command_completion_event_trb_t){},
        "USB: xHC command failed with completion code %d.\nUSB: Command TRB: %x %x\nUSB: Completion Event TRB: %x %x",
        completion.completion_code, *(uint64_t*)trb_addr, *((uint64_t*)trb_addr + 1),*(uint64_t*)comp_addr, *((uint64_t*)comp_addr + 1)
    );

    if (cmd_ring.tail == XHC_CMD_RING_SIZE - 1) {
        cmd_ring.rcs ^= 1;

        cmd_ring.buf[cmd_ring.tail].control.c ^= 1;
        cmd_ring.tail = 0;
    }

    return completion;
}

static int xhc_enable_slot(size_t port) {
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

static int xhc_allocate_transfer_ring(xhc_trb_ring_t* ret) {
    xhc_trb_t* transfer_ring_buf = VMM_alloc_pages_mmio(num_pages(sizeof(cmd_ring_buf)), PAGE_SIZE_4KB);
    memset(transfer_ring_buf, 0, sizeof(cmd_ring_buf));

    transfer_ring_buf[0] = (xhc_trb_t){.control.c = 1};

    // Set final slot in ring to Link TRB pointing to start of ring
    transfer_ring_buf[XHC_CMD_RING_SIZE - 1] = (xhc_link_trb_t){
        .ring_segment_pointer = get_paddr_mmio(transfer_ring_buf),
        .trb_type = XHC_TRB_TYPE_LINK,
        .c = 1,
        .tc = 1,
    }.raw;

    *ret = (xhc_trb_ring_t){(void*)transfer_ring_buf, XHC_TRANSFER_RING_SIZE, .rcs = 1};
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

static int xhc_address_device(size_t port, paddr_t input_ctx_paddr) {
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

static int usb_get_device_descriptor(int port) {
    xhc_trb_ring_t* ep0_ring = &port_info[port].transfer_ring;
    void* buf = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);

    ep0_ring->buf[ep0_ring->tail++] = (xhc_setup_stage_trb_t){
        .trb_type = XHC_TRB_TYPE_SETUP_STAGE, .transfer_type = 2, .trb_transfer_length = 8, .idt = 1, .bm_request_type = 0x80,
        .b_request = USB_REQ_GET_DESCRIPTOR, .w_value = 0x100, .w_length = 18, .c = 1,
    }.raw;
    ep0_ring->buf[ep0_ring->tail++] = (xhc_data_stage_trb_t){
        .trb_type = XHC_TRB_TYPE_DATA_STAGE, .dir = 1, .trb_transfer_length = 18, .data_buffer = get_paddr(buf), .c = 1,
    }.raw;
    ep0_ring->buf[ep0_ring->tail++] = (xhc_status_stage_trb_t){.trb_type = XHC_TRB_TYPE_STATUS_STAGE, .ioc = 1, .c = 1}.raw;

    xhc_doorbells[port_info[port].slot].db_target = 1;
    xhc_transfer_event_trb_t event;
    errorif(xhc_poll_completion_event(&event_ring, (void*)&event) == -1, return -1, "USB: Timed out when getting device descriptor.");
    errorif(event.completion_code != XHC_EVENT_CC_SUCCESS, return -1, "USB: Getting device descriptor failed with code %d", event.completion_code);

    port_info[port].descriptor = buf;
    kernel_log("USB: Device descriptor loaded for port %d.", port);
    return 0;
}

static int usb_get_configuration_descriptors(int port) {
    xhc_trb_ring_t* ep0_ring = &port_info[port].transfer_ring;

    usb_configuration_descriptor_t* buf = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);

    xhc_setup_stage_trb_t setup = {
        .trb_type = XHC_TRB_TYPE_SETUP_STAGE, .transfer_type = 2, .trb_transfer_length = 8, .idt = 1, .bm_request_type = 0x80,
        .b_request = USB_REQ_GET_DESCRIPTOR, .w_value = 0x200, .w_length = 9, .c = 1,
    };
    xhc_data_stage_trb_t data = {.trb_type = XHC_TRB_TYPE_DATA_STAGE, .dir = 1, .trb_transfer_length = 9, .data_buffer = get_paddr(buf), .c = 1};
    xhc_status_stage_trb_t status = {.trb_type = XHC_TRB_TYPE_STATUS_STAGE, .ioc = 1, .c = 1};

    ep0_ring->buf[ep0_ring->tail++] = setup.raw;
    ep0_ring->buf[ep0_ring->tail++] = data.raw;
    ep0_ring->buf[ep0_ring->tail++] = status.raw;

    xhc_transfer_event_trb_t event;
    xhc_doorbells[port_info[port].slot].db_target = 1;
    errorif(xhc_poll_completion_event(&event_ring, (void*)&event) == -1, return -1, "USB: Timed out when getting configuration descriptor.");
    errorif(event.completion_code != XHC_EVENT_CC_SUCCESS, return -1, "USB: Getting configuration descriptor failed with code %d", event.completion_code);

    setup.w_length = buf->w_total_length;
    data.trb_transfer_length = buf->w_total_length;

    ep0_ring->buf[ep0_ring->tail++] = setup.raw;
    ep0_ring->buf[ep0_ring->tail++] = data.raw;
    ep0_ring->buf[ep0_ring->tail++] = status.raw;

    xhc_doorbells[port_info[port].slot].db_target = 1;
    errorif(xhc_poll_completion_event(&event_ring, (void*)&event) == -1, return -1, "USB: Timed out when getting configuration descriptors.");
    errorif(event.completion_code != XHC_EVENT_CC_SUCCESS, return -1, "USB: Getting configuration descriptors failed with code %d", event.completion_code);

    port_info[port].config_descriptor = buf;
    kernel_log("USB: %d interface(s) found on port %d.", buf->b_num_interfaces, port);
    return 0;
}

static int usb_parse_device_descriptors(int port) {
    usb_descriptor_hdr_t* curr;
    for (int i = 0; i < port_info[port].config_descriptor->w_total_length; i += curr->b_length) {
        curr = (void*)port_info[port].config_descriptor + i;
        switch (curr->b_descriptor_type) {
            case USB_DESC_TYPE_CONFIGURATION:
                usb_configuration_descriptor_t* curr_config = (void*)curr;
                (void)curr_config;
                break;
            case USB_DESC_TYPE_INTERFACE:
                usb_interface_descriptor_t* curr_intr = (void*)curr;
                if (curr_intr->b_interface_class == 3 && curr_intr->b_interface_subclass == 1 && curr_intr->b_interface_protocol == 1) {
                    usb_initialise_keyboard(port, curr_intr);
                }
                break;
            case USB_DESC_TYPE_ENDPOINT:
                usb_endpoint_descriptor_t* curr_endp = (void*)curr;
                (void)curr_endp;
                break;
            case USB_DESC_TYPE_HID:
                usb_hid_descriptor_t* curr_hid = (void*)curr;
                (void)curr_hid;
                break;
            case USB_DESC_TYPE_SS_EP:
                usb_ss_ep_descriptor_t* curr_ss_ep = (void*)curr;
                (void)curr_ss_ep;
                break;
        }
    }

    return 0;
}

static int xhc_configure_endpoint(size_t port, paddr_t input_ctx_paddr) {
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

static int usb_initialise_keyboard(int port, usb_interface_descriptor_t* kb_intr) {
    kernel_log("USB: Keyboard found on port %d.", port);

    usb_endpoint_descriptor_t* kb_endp = NULL;

    usb_descriptor_hdr_t* curr = (void*)kb_intr;
    for (int i = 0; kb_endp == NULL; i += curr->b_length) {
        curr = (void*)kb_intr + i;
        if (curr->b_descriptor_type != USB_DESC_TYPE_ENDPOINT) continue;

        // After keyboard interface is found, the next endpoint descriptor must match with it
        kb_endp = (void*)curr;
    }

    xhc_trb_ring_t kb_tr;
    xhc_allocate_transfer_ring(&kb_tr);
    size_t ep_id = kb_endp->b_endpoint_address.endpoint_number;
    size_t dci = 2 * ep_id + 1;

    xhc_input_ctx_t* input_ctx = port_info[port].input_ctx;
    input_ctx->input_ctrl_ctx.add_ctx_flags = 1 | (1 << dci);
    input_ctx->input_ctrl_ctx.drop_ctx_flags = 0;

    input_ctx->slot_ctx = port_info[port].dev_ctx->slot_ctx;
    input_ctx->slot_ctx.ctx_entries = dci;

    input_ctx->ep_ctxs[dci - 1] = (xhc_endpoint_ctx_t) {
        .ep_type = XHC_EP_TYPE_INTERRUPT_IN,
        .max_packet_size = kb_endp->w_max_packet_size,
        .tr_dequeue_paddr_hi = get_paddr((void*)kb_tr.buf) >> 4,
        .dcs = kb_tr.rcs,
        .average_trb_length = 8,
        .interval = kb_endp->b_interval - 1,
        .error_count = 3,
    };

    xhc_configure_endpoint(port, get_paddr(input_ctx));

    xhc_setup_stage_trb_t setup = {
        .trb_type = XHC_TRB_TYPE_SETUP_STAGE, .trb_transfer_length = 8, .idt = 1,
        .b_request = USB_REQ_SET_CONFIGURATION, .w_value = 1, .c = 1,
    };
    xhc_status_stage_trb_t status = {.trb_type = XHC_TRB_TYPE_STATUS_STAGE, .ioc = 1, .c = 1, .dir = 1};

    xhc_trb_ring_t* ep0_ring = &port_info[port].transfer_ring;
    ep0_ring->buf[ep0_ring->tail++] = setup.raw;
    ep0_ring->buf[ep0_ring->tail++] = status.raw;

    xhc_transfer_event_trb_t event;
    xhc_doorbells[port_info[port].slot].db_target = 1;
    errorif(xhc_poll_completion_event(&event_ring, (void*)&event) == -1, return -1, "USB: Timed out when setting configuration.");
    errorif(event.completion_code != XHC_EVENT_CC_SUCCESS, return -1, "USB: Setting configuration failed with code %d", event.completion_code);

    uint64_t* buf = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);
    xhc_normal_trb_t normal = {
        .trb_type = XHC_TRB_TYPE_NORMAL, .data_buffer_paddr = get_paddr(buf), .trb_transfer_length = 8, .ioc = 1, .isp = 1, .c = 1
    };
    for (int i = 0; i < 10; i++) kb_tr.buf[kb_tr.tail++] = normal.raw;

    xhc_runtime_regs->irs[0].iman.ip = 1;
    kernel_log("%d", xhc_runtime_regs->irs[0].iman.ip);
    xhc_doorbells[port_info[port].slot].db_target = dci;
    errorif(xhc_poll_completion_event(&event_ring, (void*)&event) == -1, return -1, "USB: Timed out when getting keyboard event.");
    errorif(event.completion_code != XHC_EVENT_CC_SUCCESS, return -1, "USB: Getting keyboard event failed with code %d", event.completion_code);
    kernel_log("%x %x %x", xhc_runtime_regs->irs[0].iman.raw, xhc_opp_regs->usbcmd.raw, xhc_opp_regs->usbsts.raw);
    kernel_log("%x %x %x %x", x2apic_read(sivr), x2apic_read(tpr), rdmsr(0x811), rdmsr(0x821));

    return 0;
}

static int xhc_initialise_devices() {
    kernel_log("USB: Detecting connected devices...");

    for (size_t i = 0; i < xhc_cap_regs->hcsparams1.maxports; i++) {
        if (xhc_port_regs[i].portsc.ccs == 0 || xhc_port_regs[i].portsc.csc == 0) continue;

        kernel_log("USB: USB %d.%d device found on port %d.", port_info[i].major_version, port_info[i].minor_version, i);

        if (xhc_reset_port(i) == -1) continue;
        if (xhc_enable_slot(i) == -1) continue;
        if (xhc_allocate_transfer_ring(&port_info[i].transfer_ring) == -1) continue;
        if (xhc_get_device_context(i) == -1) continue;
        if (usb_get_device_descriptor(i) == -1) continue;
        if (usb_get_configuration_descriptors(i) == -1) continue;
        if (usb_parse_device_descriptors(i) == -1) continue;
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

    xhc_initialise_interrupts();

    xhc_initialise_event_ring();

    xhc_parse_ext_caps();

    errorif(xhc_start_controller() == -1, return -1, "USB: Initialisation falied.");

    pci_addr_t pci_base = {pcie_base};
    msi_x_table_entry_t* msi_table = PCI_get_MSI_table(pci_base, &xhc_base_bar);

    uint64_t lapic_base = rdmsr(MSR_LAPIC_BASE) & ~0xfff;
    msi_table[0].msg_addr = (void*)(lapic_base | cpu_info.lapic_id << 12);
    msi_table[0].msg_data = XHC_VECTOR;
    msi_table[0].vector_ctrl.raw = 0;
    kernel_log("%x %x", msi_table[0].raw[0], msi_table[0].raw[1]);
    *(uint32_t*)(pcie_base + 0x4) |= (1 << 10);
    kernel_log("%x", *(uint32_t*)(pcie_base + 0x4));
    xhc_runtime_regs->irs[0].iman.ie = 1;
    kernel_log("%d", xhc_runtime_regs->irs[0].iman.ip);
    __asm__ volatile("sti");

    xhc_initialise_devices();
    shutdown();

    xhc_is_initialised = true;
    kernel_log("USB: xHC Initialisation incomplete. TODO.");
    return 0;
}
