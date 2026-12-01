/* Aster C 模板：最小窗口应用（240×150）
 * 编译：./build.sh c main.c demo
 */
#include <aster/stdio.h>
#include <aster/sys.h>

#define WIN_W 240
#define WIN_H 150
#define SYS_WIN_CREATE 1070
#define SYS_WIN_MAP 1071
#define SYS_WIN_PRESENT 1072
#define SYS_WIN_POLL 1073
#define SYS_WIN_CLOSE 1074
#define SYS_WIN_TEXT 1075
#define SYS_WIN_TEXT_CLEAR 1076

static unsigned int *fb;

static void px(int x, int y, unsigned int c) {
    if (x >= 0 && x < WIN_W && y >= 0 && y < WIN_H) {
        fb[y * WIN_W + x] = c;
    }
}

int main(void) {
    long win = ast_sys3(SYS_WIN_CREATE, (long)"C 模板", WIN_W, WIN_H);
    if (win < 0) {
        return 1;
    }
    long addr = ast_sys3(SYS_WIN_MAP, 0, 0, 0);
    if (addr <= 0) {
        ast_sys1(SYS_WIN_CLOSE, 0);
        return 1;
    }
    fb = (unsigned int *)addr;
    for (int y = 0; y < WIN_H; y++) {
        for (int x = 0; x < WIN_W; x++) {
            unsigned int t = (unsigned int)(x * 255 / WIN_W);
            px(x, y, ((0x1d - t / 20) << 16) | ((0x22 - t / 24) << 8) | (0x33 - t / 30));
        }
    }
    ast_sys1(SYS_WIN_TEXT_CLEAR, 0);
    ast_sys3(SYS_WIN_TEXT, 16, 18, (long)"Aster C 模板");
    ast_sys3(SYS_WIN_TEXT, 16, 40, (long)"q 退出");
    ast_sys3(SYS_WIN_PRESENT, 0, 0, 0);
    int ev[3];
    while (1) {
        long r = ast_sys3(SYS_WIN_POLL, (long)ev, 0, 0);
        if (r == 3) {
            break;
        }
        if (r == 1 && ev[0] == 1 && (ev[1] == 'q' || ev[1] == 27)) {
            break;
        }
        ast_sys1(SYS_SLEEP, 10);
    }
    ast_sys1(SYS_WIN_CLOSE, 0);
    return 0;
}
