#include <stdint.h>

struct multiboot_info {
    uint32_t flags, mem_lower, mem_upper, boot_device, cmdline, mods_count, mods_addr;
    uint32_t syms[4], mmap_length, mmap_addr, drives_length, drives_addr;
    uint32_t config_table, boot_loader_name, apm_table, vbe_control_info, vbe_mode_info;
    uint16_t vbe_mode, vbe_interface_seg, vbe_interface_off, vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch, framebuffer_width, framebuffer_height;
    uint8_t framebuffer_bpp, framebuffer_type;
} __attribute__((packed));

uint32_t* screen;
uint32_t pitch;
int mouse_x = 512, mouse_y = 384;
uint8_t mouse_btn = 0;

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

void put_pixel(int x, int y, uint32_t color) {
    if (x >= 0 && x < 1024 && y >= 0 && y < 768) screen[y * (pitch / 4) + x] = color;
}

void draw_rect(int x, int y, int w, int h, uint32_t color) {
    for (int i = y; i < y + h; i++)
        for (int j = x; j < x + w; j++) put_pixel(j, i, color);
}

/* Γραμματοσειρά 8x8: Space(0), A-Z(1-26), 0-9(27-36), +(37), -(38), =(39), :(40) */
const uint8_t font8x8[41][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x18,0x3C,0x66,0x7E,0x66,0x66,0x66,0x00},{0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00},
    {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00},{0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00},
    {0x7E,0x60,0x60,0x78,0x60,0x60,0x7E,0x00},{0x7E,0x60,0x60,0x78,0x60,0x60,0x60,0x00},
    {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3C,0x00},{0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00},
    {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00},{0x1E,0x0C,0x0C,0x0C,0x0C,0x6C,0x38,0x00},
    {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00},{0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00},
    {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00},{0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00},
    {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},{0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00},
    {0x3C,0x66,0x66,0x66,0x6A,0x6C,0x36,0x00},{0x7C,0x66,0x66,0x7C,0x6C,0x66,0x66,0x00},
    {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00},{0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00},
    {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},{0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00},
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00},{0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00},
    {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00},{0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00},
    {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00},{0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00},
    {0x3C,0x66,0x06,0x1C,0x30,0x60,0x7E,0x00},{0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00},
    {0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x0C,0x00},{0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00},
    {0x3C,0x60,0x7C,0x66,0x66,0x66,0x3C,0x00},{0x7E,0x06,0x0C,0x18,0x30,0x30,0x30,0x00},
    {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00},{0x3C,0x66,0x66,0x3E,0x06,0x66,0x3C,0x00},
    {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00},{0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x7E,0x00,0x7E,0x00,0x00,0x00},{0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00}
};
void draw_text(int x, int y, const char* str, uint32_t color, int scale) {
    for (int k = 0; str[k] != '\0'; k++) {
        char c = str[k];
        int idx = 0;
        if (c >= 'A' && c <= 'Z') idx = c - 'A' + 1;
        else if (c >= 'a' && c <= 'z') idx = c - 'a' + 1;
        else if (c >= '0' && c <= '9') idx = c - '0' + 27;
        else if (c == '+') idx = 37;
        else if (c == '-') idx = 38;
        else if (c == '=') idx = 39;
        else if (c == ':') idx = 40;
        for (int row = 0; row < 8; row++)
            for (int col = 0; col < 8; col++)
                if (font8x8[idx][row] & (1 << (7 - col)))
                    draw_rect(x + k * (9 * scale) + col * scale, y + row * scale, scale, scale, color);
    }
}

void draw_num(int x, int y, int num, uint32_t color, int scale) {
    char buf[16];
    int i = 0, neg = 0;
    if (num == 0) { draw_text(x, y, "0", color, scale); return; }
    if (num < 0) { neg = 1; num = -num; }
    while (num > 0 && i < 14) { buf[i++] = (num % 10) + '0'; num /= 10; }
    if (neg) buf[i++] = '-';
    char out[16];
    for (int j = 0; j < i; j++) out[j] = buf[i - 1 - j];
    out[i] = '\0';
    draw_text(x, y, out, color, scale);
}

void draw_cursor(int x, int y) {
    for (int i = 0; i < 16; i++)
        for (int j = 0; j <= i && j < 11; j++)
            put_pixel(x + j, y + i, (j == 0 || i == 15 || j == i) ? 0x00000000 : 0x00FFFFFF);
}

void mouse_wait(uint8_t type) {
    uint32_t t = 100000;
    if (type == 0) { while (t--) if ((inb(0x64) & 1) == 1) return; }
    else { while (t--) if ((inb(0x64) & 2) == 0) return; }
}

void mouse_init() {
    mouse_wait(1); outb(0x64, 0xA8);
    mouse_wait(1); outb(0x64, 0x20);
    mouse_wait(0); uint8_t st = (inb(0x60) | 2);
    mouse_wait(1); outb(0x64, 0x60);
    mouse_wait(1); outb(0x60, st);
    mouse_wait(1); outb(0x64, 0xD4);
    mouse_wait(1); outb(0x60, 0xF4);
    mouse_wait(0); inb(0x60);
}

/* Μετατροπή πλήκτρων πληκτρολογίου (Scancodes) σε γράμματα */
char scancode_to_char(uint8_t sc) {
    const char map[] = {
        0, 27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b',
        '\t','Q','W','E','R','T','Y','U','I','O','P','[',']','\n',
        0, 'A','S','D','F','G','H','J','K','L',';','\'','`', 0,
        '\\','Z','X','C','V','B','N','M',',','.','/', 0, '*', 0, ' '
    };
    if (sc < sizeof(map)) return map[sc];
    return 0;
}

int str_eq(const char* a, const char* b) {
    int i = 0;
    while (a[i] && b[i]) { if (a[i] != b[i]) return 0; i++; }
    return a[i] == b[i];
}
int active_app = 1;
int start_open = 0;
int pc_folder = 0; /* 0=Root(C:), 1=Windows, 2=System32 */

char note_buf[64] = "PLUM OS 3.0 NOTES";
int note_len = 17;

char term_cmd[32] = "";
int term_len = 0;
char term_reply[48] = "TYPE HELP OR VER OR REBOOT";

int calc_val = 0, calc_prev = 0;
char calc_op = 0;

void run_terminal_cmd() {
    if (str_eq(term_cmd, "HELP")) {
        const char* r = "CMDS: HELP VER CLEAR REBOOT";
        for (int i = 0; i < 28; i++) term_reply[i] = r[i];
    } else if (str_eq(term_cmd, "VER")) {
        const char* r = "PLUM OS KERNEL V3.0 PRO";
        for (int i = 0; i < 24; i++) term_reply[i] = r[i];
    } else if (str_eq(term_cmd, "CLEAR")) {
        term_reply[0] = '\0';
    } else if (str_eq(term_cmd, "REBOOT")) {
        outb(0x64, 0xFE); /* Επανεκκίνηση CPU */
    } else {
        const char* r = "UNKNOWN COMMAND";
        for (int i = 0; i < 16; i++) term_reply[i] = r[i];
    }
    term_len = 0;
    term_cmd[0] = '\0';
}

void handle_key(char c) {
    if (active_app == 2) { /* Σημειώσεις */
        if (c == '\b' && note_len > 0) note_buf[--note_len] = '\0';
        else if (c >= ' ' && note_len < 55) { note_buf[note_len++] = c; note_buf[note_len] = '\0'; }
    } else if (active_app == 4) { /* Terminal */
        if (c == '\n') run_terminal_cmd();
        else if (c == '\b' && term_len > 0) term_cmd[--term_len] = '\0';
        else if (c >= ' ' && term_len < 28) { term_cmd[term_len++] = c; term_cmd[term_len] = '\0'; }
    }
}
void draw_active_window() {
    if (active_app == 0) return;
    /* Σκιά, λευκό παράθυρο, μωβ μπάρα τίτλου & κόκκινο Χ */
    draw_rect(224, 134, 580, 440, 0x0012081C);
    draw_rect(220, 130, 580, 440, 0x00F5F0F8);
    draw_rect(220, 130, 580, 34, 0x005C1A54);
    draw_rect(772, 137, 20, 20, 0x00E81123);
    draw_text(778, 141, "X", 0x00FFFFFF, 2);

    if (active_app == 1) { /* THIS PC & SYSTEM32 */
        draw_text(235, 140, "THIS PC - FILE EXPLORER", 0x00FFFFFF, 2);
        draw_rect(235, 175, 90, 26, 0x007A206F);
        draw_text(248, 182, "BACK", 0x00FFFFFF, 2);

        if (pc_folder == 0) {
            draw_text(235, 220, "DEVICES AND DRIVES:", 0x002B0B3F, 2);
            draw_rect(235, 255, 250, 70, 0x00FFFFFF);
            draw_rect(245, 270, 36, 36, 0x004CC9F0);
            draw_text(295, 272, "LOCAL DISK C:", 0x002B0B3F, 2);
            draw_text(295, 296, "CLICK TO OPEN", 0x007A206F, 1);
        } else if (pc_folder == 1) {
            draw_text(235, 220, "C: WINDOWS", 0x002B0B3F, 2);
            draw_rect(235, 255, 140, 90, 0x00FFFFFF);
            draw_rect(285, 268, 40, 40, 0x009D4EDD);
            draw_text(252, 318, "SYSTEM32", 0x002B0B3F, 2);
        } else if (pc_folder == 2) {
            draw_text(235, 220, "C: WINDOWS SYSTEM32", 0x00E81123, 2);
            draw_text(235, 265, "NTOSKRNL.EXE - PLUM KERNEL", 0x002B0B3F, 2);
            draw_text(235, 300, "KERNEL32.DLL - MEMORY CORE", 0x002B0B3F, 2);
            draw_text(235, 335, "PLUMGUI.SYS  - WIN11 SHELL", 0x002B0B3F, 2);
        }
    } else if (active_app == 2) { /* NOTEPAD */
        draw_text(235, 140, "PLUM NOTEPAD - TYPE NOW", 0x00FFFFFF, 2);
        draw_rect(235, 180, 550, 370, 0x00FFFFFF);
        draw_text(250, 200, note_buf, 0x00140F1C, 2);
    } else if (active_app == 3) { /* CALCULATOR */
        draw_text(235, 140, "PLUM CALCULATOR", 0x00FFFFFF, 2);
        draw_rect(240, 180, 300, 50, 0x0023192D);
        draw_num(255, 196, calc_val, 0x0038EF7D, 2);
        const char* labels[4][4] = {{"7","8","9","+"},{"4","5","6","-"},{"1","2","3","="},{"C","0","0","="}};
        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 4; c++) {
                int bx = 240 + c * 76, by = 245 + r * 65;
                draw_rect(bx, by, 70, 58, (c == 3) ? 0x007A206F : 0x00FFFFFF);
                draw_text(bx + 26, by + 20, labels[r][c], (c == 3) ? 0x00FFFFFF : 0x00000000, 2);
            }
        }
    } else if (active_app == 4) { /* TERMINAL */
        draw_text(235, 140, "PLUM OS TERMINAL", 0x00FFFFFF, 2);
        draw_rect(230, 175, 560, 385, 0x000D0D12);
        draw_text(245, 195, "PLUM KERNEL SHELL V3.0", 0x0038EF7D, 2);
        draw_text(245, 235, term_reply, 0x00E0AAFF, 2);
        draw_text(245, 285, "PLUM:", 0x0038EF7D, 2);
        draw_text(345, 285, term_cmd, 0x00FFFFFF, 2);
    }
}
void kernel_main(struct multiboot_info* mbi) {
    screen = (uint32_t*)(uint32_t)mbi->framebuffer_addr;
    pitch = mbi->framebuffer_pitch;
    mouse_init();

    int prev_click = 0;
    uint8_t cycle = 0, m_bytes[3];

    while (1) {
        /* 1. Έλεγχος Hardware (Ποντίκι & Πληκτρολόγιο PS/2) */
        uint8_t status = inb(0x64);
        if (status & 1) {
            uint8_t data = inb(0x60);
            if (status & 0x20) { /* Δεδομένα Ποντικιού */
                if (cycle == 0 && (data & 0x08)) { m_bytes[0] = data; cycle = 1; }
                else if (cycle == 1) { m_bytes[1] = data; cycle = 2; }
                else if (cycle == 2) {
                    m_bytes[2] = data; cycle = 0;
                    mouse_btn = m_bytes[0] & 0x07;
                    mouse_x += (int8_t)m_bytes[1];
                    mouse_y -= (int8_t)m_bytes[2];
                    if (mouse_x < 0) mouse_x = 0; if (mouse_x > 1010) mouse_x = 1010;
                    if (mouse_y < 0) mouse_y = 0; if (mouse_y > 750) mouse_y = 750;
                }
            } else { /* Δεδομένα Πληκτρολογίου */
                if (!(data & 0x80)) {
                    char ch = scancode_to_char(data);
                    if (ch) handle_key(ch);
                }
            }
        }

        /* 2. Επεξεργασία Κλικ Ποντικιού */
        int click = (mouse_btn & 1) && !prev_click;
        prev_click = (mouse_btn & 1);
        if (click) {
            if (mouse_x >= 12 && mouse_x <= 48 && mouse_y >= 726 && mouse_y <= 762) start_open = !start_open;
            else if (start_open && mouse_x >= 12 && mouse_x <= 252 && mouse_y >= 460 && mouse_y <= 715) {
                if (mouse_y < 545) { active_app = 1; pc_folder = 0; }
                else if (mouse_y < 585) active_app = 2;
                else if (mouse_y < 625) active_app = 3;
                else if (mouse_y < 665) active_app = 4;
                else active_app = 5; /* Shut Down */
                start_open = 0;
            } else if (active_app > 0 && mouse_x >= 772 && mouse_x <= 792 && mouse_y >= 137 && mouse_y <= 157) {
                active_app = 0;
            } else if (mouse_x >= 30 && mouse_x <= 90) {
                if (mouse_y >= 30 && mouse_y <= 95) { active_app = 1; pc_folder = 0; }
                else if (mouse_y >= 110 && mouse_y <= 175) active_app = 2;
                else if (mouse_y >= 190 && mouse_y <= 255) active_app = 3;
                else if (mouse_y >= 270 && mouse_y <= 335) active_app = 4;
            } else if (active_app == 1) {
                if (mouse_x >= 235 && mouse_x <= 325 && mouse_y >= 175 && mouse_y <= 201 && pc_folder > 0) pc_folder--;
                else if (pc_folder == 0 && mouse_x >= 235 && mouse_x <= 485 && mouse_y >= 255 && mouse_y <= 325) pc_folder = 1;
                else if (pc_folder == 1 && mouse_x >= 235 && mouse_x <= 375 && mouse_y >= 255 && mouse_y <= 345) pc_folder = 2;
            } else if (active_app == 3 && mouse_x >= 240 && mouse_x <= 540 && mouse_y >= 245 && mouse_y <= 505) {
                int c = (mouse_x - 240) / 76, r = (mouse_y - 245) / 65;
                int digits[4][4] = {{7,8,9,-1},{4,5,6,-2},{1,2,3,-3},{-4,0,0,-3}};
                int val = digits[r][c];
                if (val >= 0) calc_val = calc_val * 10 + val;
                else if (val == -1) { calc_prev = calc_val; calc_val = 0; calc_op = '+'; }
                else if (val == -2) { calc_prev = calc_val; calc_val = 0; calc_op = '-'; }
                else if (val == -3) { if (calc_op == '+') calc_val = calc_prev + calc_val; if (calc_op == '-') calc_val = calc_prev - calc_val; calc_op = 0; }
                else if (val == -4) { calc_val = 0; calc_prev = 0; calc_op = 0; }
            }
        }

        /* 3. Οθόνη Τερματισμού (Shut Down) */
        if (active_app == 5) {
            draw_rect(0, 0, 1024, 768, 0x00090312);
            draw_text(330, 360, "PLUM OS SHUT DOWN", 0x00E0AAFF, 2);
            while (1) { __asm__("hlt"); }
        }

        /* 4. Σχεδίαση Επιφάνειας Εργασίας & Taskbar */
        draw_rect(0, 0, 1024, 768, 0x002B0B3F);
        draw_rect(35, 30, 44, 44, 0x004CC9F0); draw_text(22, 80, "THIS PC", 0x00FFFFFF, 1);
        draw_rect(35, 110, 44, 44, 0x00F72585); draw_text(26, 160, "NOTES", 0x00FFFFFF, 1);
        draw_rect(35, 190, 44, 44, 0x0038EF7D); draw_text(30, 240, "CALC", 0x00FFFFFF, 1);
        draw_rect(35, 270, 44, 44, 0x00140F1C); draw_text(18, 320, "TERMINAL", 0x00FFFFFF, 1);

        draw_active_window();

        if (start_open) {
            draw_rect(12, 460, 240, 255, 0x001E1628);
            draw_text(28, 480, "PLUM OS V3.0", 0x00E0AAFF, 2);
            draw_text(28, 520, "THIS PC", 0x00FFFFFF, 2);
            draw_text(28, 560, "NOTEPAD", 0x00FFFFFF, 2);
            draw_text(28, 600, "CALCULATOR", 0x00FFFFFF, 2);
            draw_text(28, 640, "TERMINAL", 0x00FFFFFF, 2);
            draw_text(28, 680, "SHUT DOWN", 0x00FF758F, 2);
        }

        draw_rect(0, 720, 1024, 48, 0x00140F1C);
        draw_rect(12, 726, 36, 36, 0x007A206F);
        draw_text(23, 736, "P", 0x00FFFFFF, 2);
        draw_rect(60, 728, 32, 32, 0x004CC9F0);
        draw_rect(102, 728, 32, 32, 0x00F72585);

        draw_cursor(mouse_x, mouse_y);
        for (volatile int d = 0; d < 180000; d++);
    }
}