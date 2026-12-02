#!/bin/sh
# Aster 应用统一构建入口：一条命令 编译 → 链接 → 打成 .asp
#
#   ./build.sh c    main.c    demo     # C（默认）
#   ./build.sh cpp  main.cpp  demo     # C++（需要 aarch64-linux-gnu-g++）
#   ./build.sh rust main.rs   demo     # Rust（no_std，rustc 目标 aarch64-unknown-none）
#   ./build.sh asm  main.s    demo     # 汇编（aarch64-linux-gnu-as）
#   ./build.sh xn   main.xn   demo     # 星语（自研语言，编译器 tools/xingc.py）
#
# 环境变量：
#   ASTER   aster-os 仓库路径（默认 ../aster-os）
#   SDK     SDK 头文件路径（默认 ./sdk/include）
#   CROSS   交叉前缀（默认 aarch64-linux-gnu-）
#   OUT     输出目录（默认 build）
set -e
# rustup 装的 cargo/rustc 不在非登录 shell 的 PATH 里，这里兜一下
PATH="$PATH:$HOME/.cargo/bin"
export PATH
LANG_KIND=${1:-c}
SRC=${2:-main.c}
NAME=${3:-demo}
CROSS=${CROSS:-aarch64-linux-gnu-}
ASTER=${ASTER:-../aster-os}
SDK=${SDK:-./sdk/include}
OUT=${OUT:-build}
BASE=$(cd "$(dirname "$0")" && pwd)

# 三种语言共用的链接材料：crt（start.o）+ 自研 libc + 固定地址链接脚本
CRT="$ASTER/build/libc/start.o"
LIBC="$ASTER/build/libc/libasterlibc.a"
LD="$ASTER/libc/aster_user.ld"
for f in "$CRT" "$LIBC" "$LD"; do
  [ -f "$f" ] || { echo "缺 $f —— 先在 aster-os 里 make libc / make img"; exit 1; }
done
mkdir -p "$OUT"

case "$LANG_KIND" in
  c)
    ${CROSS}gcc -O2 -ffreestanding -fno-stack-protector -nostdlib -Wall -Wextra \
      -I"$SDK" -I"$ASTER/libc/include" -c "$SRC" -o "$OUT/$NAME.o"
    ;;
  cpp)
    command -v ${CROSS}g++ >/dev/null || { echo "缺 ${CROSS}g++：sudo apt install g++-aarch64-linux-gnu"; exit 1; }
    # 不带 libstdc++：异常/RTTI 全关，容器与流这类依赖运行时的部分不可用
    ${CROSS}g++ -O2 -ffreestanding -fno-stack-protector -nostdlib \
      -fno-exceptions -fno-rtti -fno-threadsafe-statics -Wall -Wextra \
      -I"$SDK" -I"$ASTER/libc/include" -c "$SRC" -o "$OUT/$NAME.o"
    ;;
  rust)
    command -v rustc >/dev/null || { echo "缺 rustc：https://rustup.rs"; exit 1; }
    # 裸机目标 + abort panic；不做 std，不用堆
    rustc --edition 2021 --target aarch64-unknown-none -C panic=abort -C opt-level=2 \
      -C relocation-model=static --crate-type staticlib --emit=obj -o "$OUT/$NAME.o" "$SRC"
    ;;
  asm)
    ${CROSS}as -I"$SDK" "$SRC" -o "$OUT/$NAME.o"
    ;;
  xn)
    # 星语（Xing）：自研语言，源码 .xn → AArch64 汇编 → 和 C 同一套 CRT/链接脚本
    python3 "$ASTER/tools/xingc.py" "$SRC" -o "$OUT/$NAME.asp" --title "$NAME"
    exit 0
    ;;
  *)
    echo "未知语言：$LANG_KIND（c / cpp / rust / asm / xn）"; exit 2;;
esac

${CROSS}ld -T "$LD" -z max-page-size=0x1000 -o "$OUT/$NAME.elf" "$CRT" "$OUT/$NAME.o" "$LIBC"
python3 "$BASE/../tools/pkgtool.py" asp "$OUT/$NAME.elf" "$OUT/$NAME.asp" --title "$NAME"
echo "→ $OUT/$NAME.asp"
