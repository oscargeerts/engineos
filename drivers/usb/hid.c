#include <stdint.h>

#include "hid.h"
#include "hid_keys.h"
#include "usb.h"
#include "xhc.h"

#include "../../kernel/device.h"
#include "../../kernel/memory.h"
#include "../../kernel/print.h"

#include "../../arch/x86/time.h"
#include "../../arch/x86/vmm.h"

#include <engineos/keyboard.h>

static void keyboard_enqueue(usb_keyboard_boot_report_t event);

static __attribute__((section("dev_keyboard_rodata"), nonstring)) const char key_char_table[NUM_KEYS] =
    "\0\0\0\0abcdefghijklmnopqrstuvwxyz1234567890\n\0\b\t -=[]\\\0;'`,./\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0/*-+\n1234567890.";
static __attribute__((section("dev_keyboard_rodata"), nonstring)) const char key_char_table_shift[NUM_KEYS] =
    "\0\0\0\0ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()\n\0\b\t _+{}|\0:\"~<>?\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0/*-+\n1234567890.";

bool usb_kbd_initialised = false;
size_t kb_slot, kb_endpoint;
static xhc_trb_ring_t keyboard_tr;

extern char __start_dev_keyboard_text, __stop_dev_keyboard_text;
extern char __start_dev_keyboard_data, __stop_dev_keyboard_data;
extern char __start_dev_keyboard_rodata, __stop_dev_keyboard_rodata;

static dev_section_t sections[KEYBOARD_NUM_DEVICE_SECTIONS];

static __attribute__((section("dev_keyboard_data"))) usb_keyboard_boot_report_t keyboard_queue[KEYBOARD_MAX_QUEUE_LEN];
static __attribute__((section("dev_keyboard_data"))) kb_state_t keyboard_state;
static __attribute__((section("dev_keyboard_data"))) size_t keyboard_queue_tail;
static __attribute__((section("dev_keyboard_data"))) bool keyboard_accept_input;

keyboard_t __attribute__((section("dev_keyboard_data"))) keyboard = {
    .key_char_table = key_char_table,
    .key_char_table_shift = key_char_table_shift,

    .queue = keyboard_queue,
    .state = &keyboard_state,
    .queue_tail = &keyboard_queue_tail,
    .accept_keyboard_input = &keyboard_accept_input,

    .key_get_char = key_get_char,
    .keyboard_dequeue = keyboard_dequeue
};

void usb_handle_keyboard_event(usb_keyboard_boot_report_t event) {
#if QEMU
    // Won't occur on real hardware; only to compensate for QEMU getting duplicate key events from host OS
    static usb_keyboard_boot_report_t prev;
    if (event.raw == prev.raw) return;
    prev = event;
#endif

    event.rsvd = 1;
    keyboard.state->event = event;
    for (int i = 0; i < USB_HID_BOOT_NUM_KEYS; i++) {
        if (event.keys[i] == KEY_CAPS_LOCK) keyboard.state->caps_lock ^= 1;
        if (event.keys[i] == KEY_NUM_LOCK) keyboard.state->num_lock ^= 1;
        if (event.keys[i] == KEY_SCROLL_LOCK) keyboard.state->scroll_lock ^= 1;
    }
    keyboard_enqueue(event);
}

void usb_queue_keyboard_buf_trb() {
    static uint64_t* keyboard_event_buf = NULL;
    if (keyboard_event_buf == NULL) keyboard_event_buf = VMM_alloc_pages_mmio(1, PAGE_SIZE_4KB);

    paddr_t buf_paddr = get_paddr(&keyboard_event_buf[keyboard_tr.tail]);
    xhc_normal_trb_t normal = {
        .trb_type = XHC_TRB_TYPE_NORMAL, .data_buffer_paddr = buf_paddr, .trb_transfer_length = 8, .ioc = 1, .isp = 1, .c = keyboard_tr.rcs
    };

    keyboard_tr.buf[keyboard_tr.tail++] = normal.raw;

    if (keyboard_tr.tail == keyboard_tr.size - 1) {
        keyboard_tr.buf[keyboard_tr.tail].control.c ^= 1;
        keyboard_tr.tail = 0;
        keyboard_tr.rcs ^= 1;
    }
}

int usb_initialise_keyboard(int port, usb_interface_descriptor_t* kb_intr) {
    kernel_log("USB: Keyboard found on port %d.", port);

    usb_endpoint_descriptor_t* kb_endp = NULL;

    usb_descriptor_hdr_t* curr = (void*)kb_intr;
    for (int i = 0; kb_endp == NULL; i += curr->b_length) {
        curr = (void*)kb_intr + i;
        if (curr->b_descriptor_type != USB_DESC_TYPE_ENDPOINT) continue;

        // After keyboard interface is found, the next endpoint descriptor must match with it
        kb_endp = (void*)curr;
    }

    xhc_allocate_transfer_ring(&keyboard_tr);
    size_t ep_id = kb_endp->b_endpoint_address.endpoint_number;
    size_t dci = 2 * ep_id + 1;

    kb_slot = port_info[port].slot;
    kb_endpoint = dci;

    xhc_input_ctx_t* input_ctx = port_info[port].input_ctx;
    input_ctx->input_ctrl_ctx.add_ctx_flags = 1 | (1 << dci);
    input_ctx->input_ctrl_ctx.drop_ctx_flags = 0;

    input_ctx->slot_ctx = port_info[port].dev_ctx->slot_ctx;
    input_ctx->slot_ctx.ctx_entries = dci;

    input_ctx->ep_ctxs[dci - 1] = (xhc_endpoint_ctx_t) {
        .ep_type = XHC_EP_TYPE_INTERRUPT_IN,
        .max_packet_size = kb_endp->w_max_packet_size,
        .tr_dequeue_paddr_hi = get_paddr((void*)keyboard_tr.buf) >> 4,
        .dcs = keyboard_tr.rcs,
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
    errorif(xhc_poll_transfer_event(&event_ring, (void*)&event) == -1, return -1, "USB: Timed out when setting configuration.");
    errorif(event.completion_code != XHC_EVENT_CC_SUCCESS, return -1, "USB: Setting configuration failed with code %d", event.completion_code);

    for (int i = 0; i < XHC_TRANSFER_RING_ENTRIES - 1; i++) {
        usb_queue_keyboard_buf_trb();
    }

    xhc_doorbells[port_info[port].slot].db_target = dci;

    usb_kbd_initialised = true;
    kernel_log("USB: HID keyboard initialised in boot protocol.");
    return 0;
}

void keyboard_request_input() {
    *keyboard.accept_keyboard_input = 1;
}

void keyboard_halt_input() {
    *keyboard.accept_keyboard_input = 0;
}

static void keyboard_enqueue(usb_keyboard_boot_report_t event) {
    static uint64_t key_enqueue_idx = 0;

    keyboard.queue[key_enqueue_idx] = event;
    key_enqueue_idx = (key_enqueue_idx + 1) % KEYBOARD_MAX_QUEUE_LEN;
}

keyboard_t* map_dev_keyboard() {
    sections[0] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_keyboard_text),
        .size = (size_t)&__stop_dev_keyboard_text - (size_t)&__start_dev_keyboard_text,
        .flags = (pt_entry_t){.p = 1, .us = 1},
    };
    sections[1] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_keyboard_data),
        .size = (size_t)&__stop_dev_keyboard_data - (size_t)&__start_dev_keyboard_data,
        .flags = (pt_entry_t){.p = 1, .rw = 1, .us = 1, .xd = 1},
    };
    sections[2] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_keyboard_rodata),
        .size = (size_t)&__stop_dev_keyboard_rodata - (size_t)&__start_dev_keyboard_rodata,
        .flags = (pt_entry_t){.p = 1, .us = 1, .xd = 1},
    };

    return (keyboard_t*)map_device(sections, KEYBOARD_NUM_DEVICE_SECTIONS, (void**)&keyboard, sizeof(keyboard));
}

void unmap_dev_keyboard(keyboard_t* kb) {
    return unmap_device((void**)kb, sizeof(keyboard_t), sections, KEYBOARD_NUM_DEVICE_SECTIONS);
}

__attribute__((section("dev_keyboard_text"))) char key_get_char(keyboard_t* kb, uint8_t code) {
    if (kb->state->event.left_shift || kb->state->event.right_shift || kb->state->caps_lock)
        return kb->key_char_table_shift[code];

    return kb->key_char_table[code];
}

__attribute__((section("dev_keyboard_text"))) usb_keyboard_boot_report_t keyboard_dequeue(keyboard_t* kb) {
    if (*kb->accept_keyboard_input == 0) return (usb_keyboard_boot_report_t){};

    usb_keyboard_boot_report_t event = kb->queue[*kb->queue_tail];
    if (kb->queue[*kb->queue_tail].rsvd != 0) {
        kb->queue[*kb->queue_tail].rsvd = 0;
        *kb->queue_tail = (*kb->queue_tail + 1) % KEYBOARD_MAX_QUEUE_LEN;
    }

    return event;
}
