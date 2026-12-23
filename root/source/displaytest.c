#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include <engineos/debug.h>
#include <engineos/display.h>
#include <engineos/keyboard.h>

#define PI 3.1415926535897932384626433837905

typedef struct {
    int x, y;
} point_t;

typedef struct {
    double u, v, w;
} bpoint_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t b:8;
        uint32_t g:8;
        uint32_t r:8;
        uint32_t:8;
    };
} rgb_t;

static inline void movnti(uint32_t* dst, uint32_t val) {
    __asm__ volatile("movnti dword ptr [%0], %1" :: "D"(dst), "S"(val));
}

static inline void draw_pixel(display_t* dp, size_t x, size_t y, rgb_t rgb) {
    movnti(dp->framebuffer + dp->video_mode->stride * y + x, rgb.raw);
}

static double sin(double x) {
    if (x < 0) return -sin(-x);
    if (x > 2*PI) return sin(x - 2*PI);
    if (x > PI) return -sin(x - PI);
    if (x > PI/2) return sin(PI - x);

    return x - x*x*x / 6 + x*x*x*x*x / 120;
}

static double cos(double x) {
    if (x < 0) return cos(-x);
    if (x > 2*PI) return cos(x - 2*PI);
    if (x > PI) return -cos(x - PI);
    if (x > PI/2) return -cos(PI - x);

    return 1 - x*x / 2 + x*x*x*x / 24;
}

static bpoint_t get_barycentric_coords(point_t v1, point_t v2, point_t v3, int x, int y) {
    // Barycentric coordinate (and later interpolation) maths from https://gist.github.com/rexim/fa2ee7351a519d4dfbcc414bde4f2400
    double det = (v1.x - v3.x)*(v2.y - v3.y) - (v2.x - v3.x)*(v1.y - v3.y);
    double u = (v2.y - v3.y)*(x - v3.x)/det - (v2.x - v3.x)*(y - v3.y)/det;
    double v = (v1.x - v3.x)*(y - v3.y)/det - (v1.y - v3.y)*(x - v3.x)/det;
    double w = 1 - u - v;

    return (bpoint_t){u, v, w};
}

static void render_frame(display_t* dp, double angle) {
    const uint8_t r1 = 255, g1 = 0,   b1 = 0;
    const uint8_t r2 = 0,   g2 = 255, b2 = 0;
    const uint8_t r3 = 0,   g3 = 0,   b3 = 255;

    const size_t w = dp->video_mode->xres;
    const size_t h = dp->video_mode->yres;
    const size_t s = dp->video_mode->stride;

    // Make square in centre of screen
    const size_t x_min = (w - h) / 2;
    const size_t x_max = (w + h) / 2;
    const size_t cw = x_max - x_min;

    const double step = 2*PI/3;

    point_t v1 = {x_min + cos(angle)*cw/2 + (double)cw/2, sin(angle)*h/2 + (double)h/2};
    point_t v2 = {x_min + cos(angle + step)*cw/2 + (double)cw/2, sin(angle + step)*h/2 + (double)h/2};
    point_t v3 = {x_min + cos(angle + 2*step)*cw/2 + (double)cw/2, sin(angle + 2*step)*h/2 + (double)h/2};

    for (int y = 0; y < h; y++) {
        for (int x = x_min; x < x_max; x++) {
            bpoint_t bp = get_barycentric_coords(v1, v2, v3, x, y);

            if (bp.u < 0 || bp.u > 1 || bp.v < 0 || bp.v > 1 || bp.w < 0 || bp.w > 1) {
                draw_pixel(dp, x, y, (rgb_t){});
                continue;
            }

            rgb_t rgb = {
                .r = bp.u*r1 + bp.v*r2 + bp.w*r3,
                .g = bp.u*g1 + bp.v*g2 + bp.w*g3,
                .b = bp.u*b1 + bp.v*b2 + bp.w*b3
            };
            draw_pixel(dp, x, y, rgb);
        }
    }
}

int main() {
    keyboard_t* kb = map_keyboard();
    display_t* dp = map_display();

    printf("Framebuffer located at 0x%lx with size %ld.\n", dp->framebuffer, *dp->framebuffer_size);
    printf("Resolution: %ldx%ld (Stride: %ld)\n", dp->video_mode->xres, dp->video_mode->yres, dp->video_mode->stride);

    memset_non_temporal(dp->framebuffer, 0, *dp->framebuffer_size);

    for (int i = 0;; i++) {
        render_frame(dp, (double)i * PI / 360);

        usb_keyboard_boot_report_t event = kb->keyboard_dequeue(kb);
        for (int j = 0; j < USB_HID_BOOT_NUM_KEYS; j++) {
            if (event.keys[j] == KEY_ESC) goto done;
        }
    }

done:
    unmap_keyboard(kb);
    unmap_display(dp);
}
