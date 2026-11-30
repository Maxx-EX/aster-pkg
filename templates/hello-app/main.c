/* Aster 应用模板：hello-app
 *
 * 一个最小可用窗口应用：开 240×150 的窗、画渐变和一块色板、
 * 点一下换色、按 q 退出。编译产物用 pkgtool asp 打成 .asp，塞进 AFS 后
 * `apps` 能看到，`launch` 能跑。
 *
 * 所有界面文字交给内核文字层（SYS_WIN_TEXT 1075），所以中文直接可用，
 * 应用自己不用带字库。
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
static unsigned int accent = 0x5b99ff;

static void px(int x, int y, unsigned int c) {
    if (x >= 0 && x < WIN_W && y >= 0 && y < WIN_H) {
        fb[y * WIN_W + x] = c;
    }
}

static void rect(int x, int y, int w, int h, unsigned int c) {
    for (int j = y; j < y + h; j++) {
        for (int i = x; i < x + w; i++) {
            px(i, j, c);
        }
    }
}

static void paint(void) {
    // 竖向渐变：深蓝 → 近黑
    for (int y = 0; y < WIN_H; y++) {
        unsigned int t = (unsigned int)(y * 255 / WIN_H);
        unsigned char r = (unsigned char)(0x1d * (255 - t) / 255 + 0x0c * t / 255);
        unsigned char g = (unsigned char)(0x22 * (255 - t) / 255 + 0x0f * t / 255);
        unsigned char b = (unsigned char)(0x33 * (255 - t) / 255 + 0x14 * t / 255);
        rect(0, y, WIN_W, 1, ((unsigned int)r << 16) | ((unsigned int)g << 8) | b);
    }
    // 色板
    rect(16, 96, 208, 22, 0x1a1e26);
    for (int i = 0; i < 6; i++) {
        unsigned int cols[6] = {0x5b99ff, 0x46c46a, 0xe0a34a, 0xe05a6a, 0x9a6ae0, 0x44c8c8};
        rect(20 + i * 34, 100, 30, 14, cols[i]);
    }
    // 强调色块
    rect(16, 20, 40, 40, accent);
    ast_sys1(SYS_WIN_TEXT_CLEAR, 0);
    ast_sys3(SYS_WIN_TEXT, 68, 22, (long)"Aster SDK 模板");
    ast_sys3(SYS_WIN_TEXT, 68, 42, (long)"点色板换色，q 退出");
    ast_sys3(SYS_WIN_PRESENT, 0, 0, 0);
}

int main(void) {
    long win = ast_sys3(SYS_WIN_CREATE, (long)"hello-app", WIN_W, WIN_H);
    if (win < 0) {
        printf("开窗失败 %ld\n", win);
        return 1;
    }
    long addr = ast_sys3(SYS_WIN_MAP, 0, 0, 0);
    if (addr <= 0) {
        printf("帧缓冲映射失败 %ld\n", addr);
        ast_sys1(SYS_WIN_CLOSE, 0);
        return 1;
    }
    fb = (unsigned int *)addr;
    paint();

    int ev[3];
    while (1) {
        long r = ast_sys3(SYS_WIN_POLL, (long)ev, 0, 0);
        if (r == 3) {
            break;
        }
        if (r == 1 && ev[0] == 1 && (ev[1] == 'q' || ev[1] == 27)) {
            break;
        }
        if (r == 1 && ev[0] == 2) {
            // 点击落在色板行：取对应颜色
            unsigned int cols[6] = {0x5b99ff, 0x46c46a, 0xe0a34a, 0xe05a6a, 0x9a6ae0, 0x44c8c8};
            if (ev[2] >= 96 && ev[2] <= 120 && ev[1] >= 16 && ev[1] <= 224) {
                int i = (ev[1] - 20) / 34;
                if (i >= 0 && i < 6) {
                    accent = cols[i];
                    paint();
                }
            }
        }
        ast_sys1(SYS_SLEEP, 12);
    }
    ast_sys1(SYS_WIN_CLOSE, 0);
    return 0;
}
