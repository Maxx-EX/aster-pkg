/* sdk/aster_app.h —— 应用侧便利层
 *
 * 把窗口 syscall 和帧缓冲绘制收成几个短函数，写应用时不必记编号：
 *
 *     #include <aster/aster_app.h>
 *     int main(void) {
 *         if (ast_win_open("demo", 240, 150) != 0) return 1;
 *         ast_gradient(0x1d2233, 0x0c0f14);
 *         ast_fill(16, 20, 40, 40, 0x5b99ff);
 *         ast_win_text(68, 24, "你好，Aster");
 *         ast_win_present();
 *         ast_app_loop();          // 等 q / Esc / 关窗
 *         return 0;
 *     }
 *
 * 只有头文件，无 .c —— 全部 static inline，进你的 ELF 时不会多出符号。
 * 依赖 sdk/include/aster/sys.h（系统调用层）。窗口 syscall 号与内核
 * exceptions.rs 一致：1070..1076。
 */
#ifndef ASTER_APP_H
#define ASTER_APP_H

#include <aster/sys.h>

#define AST_WIN_CREATE 1070
#define AST_WIN_MAP 1071
#define AST_WIN_PRESENT 1072
#define AST_WIN_POLL 1073
#define AST_WIN_CLOSE 1074
#define AST_WIN_TEXT 1075
#define AST_WIN_TEXT_CLEAR 1076
#define AST_WIN_TEXT_RGB 1077

#define AST_COL_BG 0x14161a
#define AST_COL_CARD 0x1c1f25
#define AST_COL_ACCENT 0x5b99ff
#define AST_COL_OK 0x46c46a
#define AST_COL_WARN 0xe0a34a

/* 当前窗口状态（单窗口应用够用；多窗口自己管句柄） */
static int ast_w, ast_h;
static unsigned int *ast_fb;

static inline int ast_win_open(const char *title, int w, int h) {
    ast_w = w;
    ast_h = h;
    if (ast_sys3(AST_WIN_CREATE, (long)title, w, h) < 0) {
        return -1;
    }
    long addr = ast_sys3(AST_WIN_MAP, 0, 0, 0);
    if (addr <= 0) {
        ast_sys1(AST_WIN_CLOSE, 0);
        return -2;
    }
    ast_fb = (unsigned int *)addr;
    return 0;
}

static inline void ast_win_shutdown(void) { ast_sys1(AST_WIN_CLOSE, 0); }

static inline void ast_px(int x, int y, unsigned int c) {
    if (x >= 0 && x < ast_w && y >= 0 && y < ast_h) {
        ast_fb[y * ast_w + x] = c;
    }
}

static inline void ast_fill(int x, int y, int w, int h, unsigned int c) {
    for (int j = y; j < y + h; j++) {
        for (int i = x; i < x + w; i++) {
            ast_px(i, j, c);
        }
    }
}

/* 竖向渐变：top → bottom，RGB 各通道线性插值 */
static inline void ast_gradient(unsigned int top, unsigned int bottom) {
    int tr = (top >> 16) & 0xff, tg = (top >> 8) & 0xff, tb = top & 0xff;
    int br = (bottom >> 16) & 0xff, bg = (bottom >> 8) & 0xff, bb = bottom & 0xff;
    for (int y = 0; y < ast_h; y++) {
        int k = y * 255 / (ast_h > 1 ? ast_h - 1 : 1);
        int r = (tr * (255 - k) + br * k) / 255;
        int g = (tg * (255 - k) + bg * k) / 255;
        int b = (tb * (255 - k) + bb * k) / 255;
        ast_fill(0, y, ast_w, 1, ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)b);
    }
}

static inline void ast_win_text(int x, int y, const char *s) {
    ast_sys3(AST_WIN_TEXT, x, y, (long)s);
}

static inline void ast_win_text_clear(void) { ast_sys1(AST_WIN_TEXT_CLEAR, 0); }

/* 彩色文本：同一套字体，rgb 为 0xRRGGBB；语法高亮、状态色都靠它 */
static inline void ast_win_text_rgb(int x, int y, const char *s, unsigned int rgb) {
    ast_sys4(AST_WIN_TEXT_RGB, x, y, (long)s, (long)rgb);
}

static inline void ast_win_present(void) { ast_sys3(AST_WIN_PRESENT, 0, 0, 0); }

/* 等一个事件：返回 0 继续，1 表示用户要关窗（q / Esc / 点关闭） */
static inline int ast_win_wait(int *kind, int *x, int *y) {
    int ev[3];
    long r = ast_sys3(AST_WIN_POLL, (long)ev, 0, 0);
    if (r == 3) {
        return 1;
    }
    if (r != 1) {
        ast_sleep(10);
        return 0;
    }
    if (ev[0] == 1 && (ev[1] == 'q' || ev[1] == 27)) {
        return 1;
    }
    if (kind) {
        *kind = ev[0];
    }
    if (x) {
        *x = ev[1];
    }
    if (y) {
        *y = ev[2];
    }
    return 0;
}

/* 默认主循环：q / Esc / 关窗 退出 */
static inline void ast_app_loop(void) {
    while (!ast_win_wait(0, 0, 0)) {
    }
    ast_win_shutdown();
}

#endif /* ASTER_APP_H */
