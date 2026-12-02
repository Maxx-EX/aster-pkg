# Aster 应用工具链（多语言）

一套统一入口 `build.sh`：**编译 → 按固定地址链接 → 打成 `.asp`**。
五种语言都已在本仓库实测通过（产物同样 9 KB 量级，`.asp` 能进 AFS、`launch` 能跑）：

| 语言 | 入口 | 编译器 | 实测产物 | 备注 |
|---|---|---|---|---|
| C | `main.c` | `aarch64-linux-gnu-gcc` | 9192 B `.asp` | 默认，最稳 |
| C++ | `main.cpp` | `aarch64-linux-gnu-g++` | 9208 B `.asp` | 类/引用可用，不带 libstdc++（无 iostream/std::string） |
| Rust | `main.rs` | `rustc --target aarch64-unknown-none` | 9272 B `.asp` | `no_std` + `panic=abort`，syscall 直接 `svc #0` |
| 汇编 | `main.s` | `aarch64-linux-gnu-as` | 9440 B `.asp` | 手写 AArch64，`x8` 传调用号 |
| 星语 | `main.xn` | `tools/xingc.py`（自研） | 9272 B `.asp` | 系统自带语言，编成原生 ELF 再打 `.asp` |

## 用法

```sh
git clone https://github.com/Maxx-EX/aster-os && cd aster-os && make img   # 先要有 build/libc
git clone https://github.com/Maxx-EX/aster-pkg && cd aster-pkg/toolchains

ASTER=../../aster-os SDK=../sdk/include ./build.sh c   templates/c/main.c    demo_c
ASTER=../../aster-os SDK=../sdk/include ./build.sh cpp templates/cpp/main.cpp demo_cpp
ASTER=../../aster-os SDK=../sdk/include ./build.sh rust templates/rust/main.rs demo_rust
ASTER=../../aster-os SDK=../sdk/include ./build.sh asm templates/asm/main.s  demo_asm
```

产物在 `build/demo_*.asp`，塞进镜像就出现：

```sh
cp build/demo_c.asp ../../aster-os/build/apps/ && cd ../../aster-os && make img
```

## 环境依赖

```sh
sudo apt install gcc-aarch64-linux-gnu g++-aarch64-linux-gnu binutils-aarch64-linux-gnu
curl https://sh.rustup.rs -sSf | sh            # rustc 就够了，不需要 std
```

不需要 Zig / Go / Clang 也能跑上面四种（星语是自己实现的第五种）。**Go 暂不支持**：Go 运行时要求自己的调度与
内存管理，裸机 EL0 下没有对应的 runtime 移植，硬塞进来的二进制跑不起来 —— 与其发一个
"能编不能跑"的模板，不如先不列。

## 为什么能跨语言

三种编译产物都只要求两件事：**入口符号 `main`**、**AArch64 指令集**。
链接用的都是同一套材料：

- `libc/aster_user.ld`：固定加载地址、把 `.text/.rodata/.data/.bss` 排好；
- `build/libc/start.o`：设栈、调 `main`、退出；
- `build/libc/libasterlibc.a`：`printf`/`open`/`readdir`/`malloc` 这套 syscall 封装。

所以 C++ 只多了构造初始化与 name mangling（`main` 用 `extern "C"` 保住符号），
Rust 只多了 panic handler 与 `#![no_std]`，汇编则完全手写。加新语言照这个契约做就行。
