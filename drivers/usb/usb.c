#include <stdint.h>

#include "usb.h"
#include "hid.h"
#include "xhc.h"
#include "xhc_trbs.h"

#include "../../kernel/macros.h"

#include "../../arch/x86/vmm.h"

int usb_get_device_descriptor(int port) {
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

int usb_get_configuration_descriptors(int port) {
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

int usb_parse_device_descriptors(int port) {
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
