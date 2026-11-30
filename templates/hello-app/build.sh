#!/bin/sh
# 编译成 EL0 ELF，再打成 .asp 应用包
set -e
NAME=${NAME:-helloapp}
CROSS=${CROSS:-aarch64-linux-gnu-}
ASTER=${ASTER:-../aster-os}

mkdir -p build
${CROSS}gcc -O2 -ffreestanding -fno-stack-protector -nostdlib -Wall -Wextra \
  -I"${SDK:-../../sdk/include}" -I"$ASTER/libc/include" main.c -o build/$NAME.o
${CROSS}ld -T "$ASTER/libc/aster_user.ld" -z max-page-size=0x1000 \
  -o build/$NAME.elf build/$NAME.o "$ASTER/build/libc/start.o" "$ASTER/build/libc/libasterlibc.a"
python3 ../tools/pkgtool.py asp build/$NAME.elf build/$NAME.asp --title "hello-app"
echo "→ build/$NAME.asp"
echo "装进镜像：cp build/$NAME.asp \$ASTER/build/apps/ 然后 make img（或 make）"
