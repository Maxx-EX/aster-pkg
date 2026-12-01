/* Aster C++ 模板：同一套 syscall，C++ 侧只多了类与引用
 * 注意：不带 libstdc++（-nostdlib++），std::string / iostream 这类依赖运行时的不可用，
 * 也就是"C++ 语言本身可用，标准库容器不可用"。文字仍走内核文字层。
 * 编译：./build.sh cpp main.cpp demo
 */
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

struct Surface {
    unsigned int *p;
    int w, h;
    void fill(unsigned int c) const {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) p[y * w + x] = c;
    }
    void block(int x0, int y0, int bw, int bh, unsigned int c) const {
        for (int y = y0; y < y0 + bh && y < h; y++)
            for (int x = x0; x < x0 + bw && x < w; x++) p[y * w + x] = c;
    }
};

extern "C" int main() {
    long win = ast_sys3(SYS_WIN_CREATE, (long)"C++ 模板", WIN_W, WIN_H);
    if (win < 0) return 1;
    long addr = ast_sys3(SYS_WIN_MAP, 0, 0, 0);
    if (addr <= 0) { ast_sys1(SYS_WIN_CLOSE, 0); return 1; }
    Surface s{(unsigned int *)addr, WIN_W, WIN_H};
    s.fill(0x141826);
    s.block(16, 16, WIN_W - 32, 2, 0x2b3446);
    s.block(16, 100, 120, 30, 0x22406a);
    ast_sys1(SYS_WIN_TEXT_CLEAR, 0);
    ast_sys3(SYS_WIN_TEXT, 16, 30, (long)"Aster C++ 模板");
    ast_sys3(SYS_WIN_TEXT, 16, 56, (long)"类、引用、构造初始化都可用");
    ast_sys3(SYS_WIN_PRESENT, 0, 0, 0);
    int ev[3];
    while (1) {
        long r = ast_sys3(SYS_WIN_POLL, (long)ev, 0, 0);
        if (r == 3) break;
        if (r == 1 && ev[0] == 1 && (ev[1] == 'q' || ev[1] == 27)) break;
        ast_sys1(SYS_SLEEP, 10);
    }
    ast_sys1(SYS_WIN_CLOSE, 0);
    return 0;
}
