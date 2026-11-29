/*
 * r11s touch boot menu - freestanding aarch64 static binary
 * framebuffer UI + touchscreen + volume keys
 * exits: 1 = Debian, 2 = Arch
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long u64;
typedef long s64;
typedef int s32;

#define AT_FDCWD (-100)
#define O_RDONLY 0
#define O_RDWR 2
#define SYS_NANOSLEEP 35
#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_SHARED 1
#define POLLIN 1

struct timespec_s { s64 sec, nsec; };
struct pollfd_s { int fd; short events; short revents; };
struct input_event_s { s64 sec; s64 usec; u16 type; u16 code; s32 value; };
struct input_absinfo_s { s32 value, minimum, maximum, fuzz, flat, resolution; };
struct fb_bitfield_s { u32 offset, length, msb_right; };
struct fb_var_screeninfo_s {
    u32 xres, yres, xres_virtual, yres_virtual, xoffset, yoffset;
    u32 bits_per_pixel, grayscale;
    struct fb_bitfield_s red, green, blue, transp;
    u32 nonstd, activate, height, width, accel_flags;
    u32 pixclock, left_margin, right_margin, upper_margin, lower_margin;
    u32 hsync_len, vsync_len, sync, vmode, rotate, colorspace;
    u32 reserved[4];
};
struct fb_fix_screeninfo_s {
    char id[16]; u64 smem_start; u32 smem_len, type, type_aux, visual;
    u16 xpanstep, ypanstep, ywrapstep; u32 line_length;
    u64 mmio_start; u32 mmio_len, accel; u16 capabilities, reserved[2];
};

static inline s64 sys6(s64 n, s64 a, s64 b, s64 c, s64 d, s64 e, s64 f) {
    register s64 x8 __asm__("x8") = n;
    register s64 x0 __asm__("x0") = a;
    register s64 x1 __asm__("x1") = b;
    register s64 x2 __asm__("x2") = c;
    register s64 x3 __asm__("x3") = d;
    register s64 x4 __asm__("x4") = e;
    register s64 x5 __asm__("x5") = f;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5) : "memory");
    return x0;
}
#define sys_openat(p, fl) sys6(56, AT_FDCWD, (s64)(p), (s64)(fl), 0, 0, 0)
#define sys_openat3(p, fl, mo) sys6(56, AT_FDCWD, (s64)(p), (s64)(fl), (s64)(mo), 0, 0)
#define sys_close(f) sys6(57, (s64)(f), 0, 0, 0, 0, 0)
#define sys_read(f, b, n) sys6(63, (s64)(f), (s64)(b), (s64)(n), 0, 0, 0)
#define sys_ioctl(f, r, a) sys6(29, (s64)(f), (s64)(r), (s64)(a), 0, 0, 0)
#define sys_mmap(a, b, c, d, e, f) sys6(222, (s64)(a), (s64)(b), (s64)(c), (s64)(d), (s64)(e), (s64)(f))
#define sys_ppoll(a, b, c) sys6(73, (s64)(a), (s64)(b), (s64)(c), 0, 0, 0)
#define sys_exit(c) sys6(93, (s64)(c), 0, 0, 0, 0, 0)
static void msleep(s64 ms) { struct timespec_s ts; ts.sec = ms / 1000; ts.nsec = (ms % 1000) * 1000000; sys6(SYS_NANOSLEEP, (s64)&ts, 0, 0, 0, 0, 0); }

#define _IOC(dir, type, nr, size) (((dir) << 30) | (((size) & 0x3fff) << 16) | (((type) & 0xff) << 8) | ((nr) & 0xff))
#define EVIOCGABS(abs) _IOC(2, 'E', 0x40 + (abs), sizeof(struct input_absinfo_s))
#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602

#define ABS_X 0
#define ABS_Y 1
#define ABS_MT_POSITION_X 0x35
#define ABS_MT_POSITION_Y 0x36
#define ABS_MT_TRACKING_ID 0x39
#define EV_SYN 0
#define EV_KEY 1
#define EV_ABS 3
#define BTN_TOUCH 0x14a
#define KEY_VOLUMEUP 115
#define KEY_VOLUMEDOWN 114
#define KEY_POWER 116

#include "menu_assets.h"

static u32 *fb = 0;
static int fb_w = 0, fb_h = 0, fb_stride = 0;
static const u32 BG_TOP = 0xff131c30, BG_BOT = 0xff05080f;
static const u32 BOX = 0xff1b2740, BOX_SEL = 0xff2f7dff, TXT = 0xffeaf0ff, DIM = 0xff93a3c0;

static u32 lerp(u32 a, u32 b, int t, int m) {
    int r = ((a >> 16) & 0xff) * (m - t) / m + ((b >> 16) & 0xff) * t / m;
    int g = ((a >> 8) & 0xff) * (m - t) / m + ((b >> 8) & 0xff) * t / m;
    int bl = (a & 0xff) * (m - t) / m + (b & 0xff) * t / m;
    return 0xff000000u | (r << 16) | (g << 8) | bl;
}

static void put_px(int lx, int ly, u32 c) {
    if (lx < 0 || ly < 0 || lx >= fb_w || ly >= fb_h) return;
    fb[(fb_h - 1 - ly) * fb_stride + (fb_w - 1 - lx)] = c;
}
static void fill_rect(int x, int y, int w, int h, u32 c) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) put_px(x + i, y + j, c);
}
static void border_rect(int x, int y, int w, int h, int t, u32 c) {
    fill_rect(x, y, w, t, c); fill_rect(x, y + h - t, w, t, c);
    fill_rect(x, y, t, h, c); fill_rect(x + w - t, y, t, h, c);
}
static int str_eq(const char *a, const char *b) {
    int i = 0; while (a[i] && b[i]) { if (a[i] != b[i]) return 0; i++; } return a[i] == b[i];
}
static const menu_asset_t *asset(const char *name) {
    for (int i = 0; menu_assets[i].name; i++) if (str_eq(menu_assets[i].name, name)) return &menu_assets[i];
    return 0;
}
static void draw_asset(const char *name, int cx, int cy, u32 c) {
    const menu_asset_t *a = asset(name);
    if (!a) return;
    int stride = (a->w + 7) / 8, x0 = cx - a->w / 2, y0 = cy - a->h / 2;
    for (int y = 0; y < a->h; y++)
        for (int x = 0; x < a->w; x++)
            if (a->bits[y * stride + (x >> 3)] & (0x80 >> (x & 7))) put_px(x0 + x, y0 + y, c);
}

static int btn_x, btn_w, deb_y, deb_h, arch_y, arch_h;

static void draw_ui(int sel) {
    for (int y = 0; y < fb_h; y++) {
        u32 c = lerp(BG_TOP, BG_BOT, y, fb_h);
        for (int x = 0; x < fb_w; x++) put_px(x, y, c);
    }
    fill_rect(btn_x, deb_y, btn_w, deb_h, BOX);
    fill_rect(btn_x, arch_y, btn_w, arch_h, BOX);
    border_rect(btn_x, deb_y, btn_w, deb_h, 6, sel == 0 ? BOX_SEL : 0xff2b3b5e);
    border_rect(btn_x, arch_y, btn_w, arch_h, 6, sel == 1 ? BOX_SEL : 0xff2b3b5e);
    draw_asset("title", fb_w / 2, 240, TXT);
    draw_asset("subtitle", fb_w / 2, 370, DIM);
    draw_asset("debian", fb_w / 2, deb_y + deb_h / 2 - 45, TXT);
    draw_asset("debian_sub", fb_w / 2, deb_y + deb_h / 2 + 65, DIM);
    draw_asset("arch", fb_w / 2, arch_y + arch_h / 2 - 45, TXT);
    draw_asset("arch_sub", fb_w / 2, arch_y + arch_h / 2 + 65, DIM);
    draw_asset("hint", fb_w / 2, fb_h - 150, DIM);
}

static int open_fb(void) {
    for (int try = 0; try < 40; try++) {
        int fd = (int)sys_openat("/dev/fb0", O_RDWR);
        if (fd >= 0) {
            struct fb_var_screeninfo_s vi; struct fb_fix_screeninfo_s fi;
            if (sys_ioctl(fd, FBIOGET_VSCREENINFO, &vi) >= 0 &&
                sys_ioctl(fd, FBIOGET_FSCREENINFO, &fi) >= 0 &&
                vi.bits_per_pixel == 32 && vi.xres > 0 && vi.yres > 0) {
                fb_w = vi.xres; fb_h = vi.yres; fb_stride = fi.line_length / 4;
                fb = (u32 *)sys_mmap(0, (u64)fi.line_length * vi.yres, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
                if ((s64)fb > 0) return 0;
            }
        }
        msleep(100);
    }
    return -1;
}

static int tty_fd = -1;
static void tty_puts(const char *s) { if (tty_fd >= 0) { u64 n = 0; while (s[n]) n++; sys6(64, tty_fd, (s64)s, (s64)n, 0, 0, 0); } }

static int log_fd = -1;
static s64 now_ms(void) { struct timespec_s ts; sys6(113, 0, (s64)&ts, 0, 0, 0, 0); return ts.sec * 1000 + ts.nsec / 1000000; }
static void log_puts(const char *s) { if (log_fd >= 0) { u64 n = 0; while (s[n]) n++; sys6(64, log_fd, (s64)s, (s64)n, 0, 0, 0); } }
static void log_int(int v) { char b[12]; int i = 0; if (v < 0) { log_puts("-"); v = -v; } if (v == 0) b[i++]='0'; while (v > 0) { b[i++] = '0' + v % 10; v /= 10; } for (int j = i - 1; j >= 0; j--) { char c[2] = {b[j], 0}; log_puts(c); } }

static int read_default(void) {
    int fd = (int)sys_openat("/tmp/default", O_RDONLY);
    if (fd < 0) return 0;
    char c = 0; sys_read(fd, &c, 1); sys_close(fd);
    return (c == 'a' || c == 'A') ? 1 : 0;
}

static const char *EV[8] = {"/dev/input/event0","/dev/input/event1","/dev/input/event2","/dev/input/event3","/dev/input/event4","/dev/input/event5","/dev/input/event6","/dev/input/event7"};

static struct input_absinfo_s ax, ay;
static int have_touch = 0;

static void map_touch(int rx, int ry, int *lx, int *ly) {
    int sx = ax.maximum - ax.minimum, sy = ay.maximum - ay.minimum;
    if (sx <= 0) sx = 1; if (sy <= 0) sy = 1;
    int tx = (rx - ax.minimum) * fb_w / sx;
    int ty = (ry - ay.minimum) * fb_h / sy;
    if ((sx > sy) != (fb_w > fb_h)) { int t = tx; tx = ty; ty = t; }
    *lx = fb_w - 1 - tx; *ly = fb_h - 1 - ty;
}

static int ev_fds[8], ev_nf = 0, ev_touch = -1;

static void open_inputs(void) {
    for (int i = 0; i < 8; i++) {
        int fd = (int)sys_openat(EV[i], O_RDONLY);
        if (fd < 0) continue;
#ifndef DISABLE_TOUCH
        struct input_absinfo_s xi, yi;
        if (ev_touch < 0 && sys_ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &xi) >= 0 &&
            sys_ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &yi) >= 0) {
            ax = xi; ay = yi; ev_touch = fd;
        }
#endif
        ev_fds[ev_nf++] = fd;
    }
}

static void console_menu(int defsel) {
    tty_fd = (int)sys_openat("/dev/tty0", O_RDWR);
    if (tty_fd < 0) tty_fd = (int)sys_openat("/dev/console", O_RDWR);
    tty_puts("\033[2J\033[H\r\n  R11S dual boot (no framebuffer)\r\n\r\n"
             "   volume up   -> Debian\r\n   volume down -> Arch\r\n\r\n   auto in 5s (");
    tty_puts(defsel ? "Arch" : "Debian");
    tty_puts(")\r\n");
    open_inputs();
    struct pollfd_s pfd[8];
    for (int i = 0; i < ev_nf; i++) { pfd[i].fd = ev_fds[i]; pfd[i].events = POLLIN; pfd[i].revents = 0; }
    int sel = defsel;
    for (int round = 0; round < 5; round++) {
        struct timespec_s tmo = {1, 0};
        s64 r = sys_ppoll(pfd, ev_nf, &tmo);
        if (r <= 0) continue;
        for (int i = 0; i < ev_nf; i++) {
            if (!(pfd[i].revents & POLLIN)) continue;
            struct input_event_s ev;
            if (sys_read(ev_fds[i], &ev, sizeof(ev)) != (s64)sizeof(ev)) { pfd[i].revents = 0; continue; }
            pfd[i].revents = 0;
            if (ev.type == EV_KEY && ev.value == 1 && ev.code == KEY_VOLUMEUP) { sel = 0; sys_exit(1); }
            if (ev.type == EV_KEY && ev.value == 1 && ev.code == KEY_VOLUMEDOWN) { sel = 1; sys_exit(2); }
        }
    }
    sys_exit(sel == 0 ? 1 : 2);
}

void _start(void) {
    log_fd = (int)sys_openat3("/newroot/touch.log", 0x41, 0600);
    log_puts("=== bootmenu-touch start ===\n");
    if (open_fb() < 0) { log_puts("fb open failed -> console menu\n"); console_menu(read_default()); }
    log_puts("fb "); log_int(fb_w); log_puts("x"); log_int(fb_h); log_puts(" stride "); log_int(fb_stride); log_puts("\n");

    btn_x = 70; btn_w = fb_w - 140;
    deb_h = fb_h / 5; arch_h = fb_h / 5;
    deb_y = fb_h / 3 - deb_h / 2;
    arch_y = deb_y + deb_h + fb_h / 12;

    int sel = read_default();

    /* touch debug log on userdata */
    log_fd = (int)sys_openat3("/newroot/touch.log", 0x41, 0600); /* O_WRONLY|O_CREAT */
    log_puts("menu start\n");

    /* initial input scan; touch may appear later -> rescan each second */
    open_inputs();
    log_puts("inputs "); log_int(ev_nf); log_puts(" touchfd "); log_int(ev_touch); log_puts("\n");
    int *fds = ev_fds, nf = ev_nf, touch_fd = ev_touch;
    struct pollfd_s pfd[8];
    for (int i = 0; i < nf; i++) { pfd[i].fd = fds[i]; pfd[i].events = POLLIN; pfd[i].revents = 0; }

    draw_ui(sel);

    int tx = 0, ty = 0, down = 0, prev_down = 0, have_pos = 0, done = 0, fired = 0;
    s64 menu_t0 = now_ms();

    for (;;) {
        struct timespec_s tmo = {1, 0};
        s64 r = sys_ppoll(pfd, nf, &tmo);
        if (r == 0) {
            if (!have_touch) {
                /* rescan for newly appeared touch device */
                for (int i = ev_nf; i < 8; i++) {
                    int fd = (int)sys_openat(EV[i], O_RDONLY);
                    if (fd < 0) continue;
                    struct input_absinfo_s xi, yi;
                    if (sys_ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &xi) >= 0 &&
                        sys_ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &yi) >= 0) {
                        ax = xi; ay = yi; ev_touch = fd; have_touch = 1;
                    }
                    ev_fds[ev_nf++] = fd;
                }
                nf = ev_nf; touch_fd = ev_touch;
                for (int i = 0; i < nf; i++) { pfd[i].fd = fds[i]; pfd[i].events = POLLIN; pfd[i].revents = 0; }
            }
            continue;
        }
        if (r < 0) continue;
        for (int i = 0; i < nf; i++) {
            if (!(pfd[i].revents & POLLIN)) continue;
            struct input_event_s ev;
            if (sys_read(fds[i], &ev, sizeof(ev)) != (s64)sizeof(ev)) { pfd[i].revents = 0; continue; }
            pfd[i].revents = 0;
            if (ev.type == EV_KEY && ev.value == 1) {
                if (ev.code == KEY_VOLUMEUP) { sel = 0; draw_ui(sel); log_puts("key up sel=0\n"); }
                else if (ev.code == KEY_VOLUMEDOWN) { sel = 1; draw_ui(sel); log_puts("key down sel=1\n"); }
                else if (ev.code == KEY_POWER) { done = 1; log_puts("key power confirm\n"); }
            }
            if (fds[i] != touch_fd) continue;
            if (ev.type == EV_ABS && (ev.code == ABS_MT_POSITION_X || ev.code == ABS_X)) { tx = ev.value; have_pos = 1; }
            else if (ev.type == EV_ABS && (ev.code == ABS_MT_POSITION_Y || ev.code == ABS_Y)) { ty = ev.value; have_pos = 1; }
            else if (ev.type == EV_KEY && ev.code == BTN_TOUCH) { prev_down = down; down = ev.value; }
            else if (ev.type == EV_ABS && ev.code == ABS_MT_TRACKING_ID) { prev_down = down; down = (ev.value >= 0); }
            else if (ev.type == EV_SYN && ev.code == 0) {
                if (down && !prev_down) { fired = 0; }
                if (down && !fired && have_pos && (now_ms() - menu_t0) > 1200) {
                    fired = 1;
                    int lx, ly;
                    map_touch(tx, ty, &lx, &ly);
                    log_puts("tap raw="); log_int(tx); log_puts(","); log_int(ty);
                    log_puts(" logical="); log_int(lx); log_puts(","); log_int(ly);
                    log_puts(" sel="); log_int(sel); log_puts("\n");
                    if (lx >= btn_x && lx < btn_x + btn_w && ly >= deb_y && ly < deb_y + deb_h) { done = 1; sel = 0; }
                    else if (lx >= btn_x && lx < btn_x + btn_w && ly >= arch_y && ly < arch_y + arch_h) { done = 1; sel = 1; }
                    else { sel = (ly < arch_y) ? 0 : 1; draw_ui(sel); }
                }
                if (!down && prev_down) { prev_down = 0; }
            }
        }
        if (done) { log_puts("choose "); log_int(sel); log_puts("\n"); sys6(57, (s64)log_fd, 0, 0, 0, 0, 0); sys_exit(sel == 0 ? 1 : 2); }
    }
}
