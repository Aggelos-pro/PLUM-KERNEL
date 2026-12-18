#include <stdint.h>

struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower, mem_upper, boot_device, cmdline, mods_count, mods_addr;
    uint32_t syms[4], mmap_length, mmap_addr, drives_length, drives_addr;
    uint32_t config_table, boot_loader_name, apm_table;
    uint32_t vbe_control_info, vbe_mode_info;
    uint16_t vbe_mode, vbe_interface_seg, vbe_interface_off, vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch, framebuffer_width, framebuffer_height;
    uint8_t framebuffer_bpp, framebuffer_type;
} __attribute__((packed));

uint32_t* screen;
uint32_t pitch;

void put_pixel(int x, int y, uint32_t color) {
    if (x >= 0 && x < 1024 && y >= 0 && y < 768) {
        screen[y * (pitch / 4) + x] = color;
    }
}

void draw_rect(int x, int y, int w, int h, uint32_t color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            put_pixel(j, i, color);
        }
    }
}

void draw_plum_logo_P(int x, int y) {
    uint32_t purple_bg = 0x007A206F;
    uint32_t white = 0x00FFFFFF;

    draw_rect(x, y, 36, 36, purple_bg);
    draw_rect(x + 11, y + 7, 4, 22, white);
    draw_rect(x + 11, y + 7, 14, 4, white);
    draw_rect(x + 11, y + 16, 14, 4, white);
    draw_rect(x + 21, y + 7, 4, 13, white);
}

void draw_window(int x, int y, int w, int h) {
    draw_rect(x + 4, y + 4, w, h, 0x0012081C);
    draw_rect(x, y, w, h, 0x00F5F0F8);
    draw_rect(x, y, w, 32, 0x005C1A54);
    draw_rect(x + w - 28, y + 6, 20, 20, 0x00E81123);
}

void kernel_main(struct multiboot_info* mbi) {
    screen = (uint32_t*)(uint32_t)mbi->framebuffer_addr;
    pitch = mbi->framebuffer_pitch;

    draw_rect(0, 0, 1024, 768, 0x002B0B3F);
    draw_rect(30, 30, 48, 48, 0x004CC9F0);
    draw_rect(30, 110, 48, 48, 0x009D4EDD);
    draw_window(220, 140, 580, 420);
    draw_rect(0, 720, 1024, 48, 0x00140F1C);
    draw_plum_logo_P(12, 726);
    draw_rect(60, 728, 32, 32, 0x007209B7);
    draw_rect(102, 728, 32, 32, 0x003A86FF);

    while (1) { __asm__("hlt"); }
}