# aster-pkg

Aster（星芒）系统的**包格式与打包工具链**。三种格式、一个工具、零依赖：
把 ELF 打成应用包、把文件打成软件包、把镜像打成更新包，全部能在
一条命令里做完，也能在 CI 里当校验器用。

配合主仓库 [`Maxx-EX/aster-os`](https://github.com/Maxx-EX/aster-os) 使用。

## 三种包

| 扩展名 | 格式 | 头字节 | 干什么 | 谁认它 |
|---|---|---|---|---|
| `.asp` | ASPA | 32 | 应用：32 字节头 + 原样 ELF | `apps` / `launch` / 桌面图标 |
| `.ase` | ASEPKG1 | 96 | 软件包：名/版本/分类/描述 + CRC32 + 包体 | `pkg` 七个子命令 / 设置包页 |
| `.aup` | AUP1 | 28 | 更新包：版本/构建/CRC32 + **EX3 机器指纹** | 引导器 / `aup` |

细节分别见 [`spec/ASPA.md`](spec/ASPA.md)、[`spec/ASEPKG1.md`](spec/ASEPKG1.md)、
[`spec/AUP1.md`](spec/AUP1.md)。三份规范都写死了偏移、长度、字节序和失败判据，
所以别的语言也能照着实现，不必依赖本仓库的 Python。

## 快速开始

```sh
# 1. 应用：编译好的 EL0 ELF → .asp（标题进窗口和任务栏）
python3 tools/pkgtool.py asp build/helloapp.elf build/helloapp.asp --title "hello-app"

# 2. 软件包：真实包体 → .ase（不给 --payload 就生成 48 字节占位体，和内核里 310 个包一致）
python3 tools/pkgtool.py ase hello 1.0.0 sys "示例软件包" build/hello.ase --payload build/hello.bin

# 3. 更新包：绑本机 EX3 指纹
python3 tools/pkgtool.py aup build/update.aup --payload build/aster-data.img \
    --ver 0x0101 --build 7 --ex3 $(cat /proc/ex3)

# 4. 认格式 + 拆字段 + 校验 CRC（三种包和裸 ELF 都能看，退出码 0/2/3）
python3 tools/pkgtool.py inspect build/hello.asp
```

拿到 `.asp` 之后进系统：

```sh
cp build/helloapp.asp $ASTER_OS/build/apps/    # 或直接拷进 AFS 的 /apps/
make img                                       # 重做镜像，启动后 apps 就能看到
```

## 打补丁（.aup 完整流程）

```sh
# 1. 本机 EX3（前 12 字节就是包头要绑的指纹）
cat /proc/ex3          # 真机；QEMU 看启动日志里的 [ASTER-SIGN] EX3
# 2. 打补丁
python3 tools/pkgtool.py aup build/p1.aup --payload build/aedit.asp \
    --ver 0x0101 --build 8 --ex3 $(cat /proc/ex3)
# 3. 系统内先验后装
aup p1.aup             # 魔数 / 长度 / CRC32 / EX3，四项全过才交给 update
```

`examples/patch-0.9.5-p1.aup` 是真实样例：16352 字节包体、CRC32 `a5453616`、
绑 `5994491FACE50680CF53DC00`，`pkgtool inspect` 与系统内 `aup` 结论一致。
规范见 [`spec/AUP1.md`](spec/AUP1.md)。

## 校验（给 CI）

```sh
for f in dist/*.asp dist/*.ase dist/*.aup; do
  python3 tools/pkgtool.py verify "$f" || exit 1
done
```

`verify` = `inspect` 的判据，逐项比魔数、偏移、长度、CRC32；任一项不符退 2，
认不出格式退 3。用它守住"发出去的包一定是自洽的"。

## SDK 与模板

- `sdk/include/aster/stdio.h`、`sdk/include/aster/sys.h` —— 从主仓库 libc 同步的
  系统调用层（`SYS_WRITE 64`、`SYS_EXIT 93`、`SYS_SLEEP 1000`、窗口 1070–1076、
  用户 VA 布局常量）。写应用只依赖这两个头。
- `sdk/include/aster/aster_app.h` —— 应用侧便利层：`ast_win_open/ast_win_map/ast_win_text/
  ast_win_present/ast_win_shutdown`、`ast_fill/ast_gradient`，把裸 syscall 收成
  几个短函数。
- `templates/hello-app/` —— 最小可用窗口应用（240×150、渐变、色板、点击换色、
  `q` 退出）+ `build.sh`（交叉编译 + 自动打包一条龙）。
- `python3 tools/pkgtool.py new myapp` —— 直接按模板生成一份带 `build.sh` 的工程。

界面文字统一交给内核文字层（`SYS_WIN_TEXT 1075`），应用不用带字库，中文直接可用。

## 目录

```
spec/                 三份格式规范（字节级）
tools/pkgtool.py      asp / ase / aup / inspect / verify / new
sdk/include/aster/    stdio.h、sys.h（系统调用层）
sdk/include/aster/aster_app.h  窗口与绘制便利函数
templates/hello-app/  应用模板 + build.sh
examples/             三种格式的示例包（inspect 可复核）
```

## 与系统的对应

| 包 | 内核侧实现 | 说明 |
|---|---|---|
| `.asp` | `kernel/src/apps.rs` | 扫 AFS 认 `ASPA` 魔数，`launch` 把 ELF 读进 `0x44400000` 起 EL0 任务 |
| `.ase` | `kernel/src/pkgidx.rs`（310 条 `include_bytes!`）+ `shell.rs` 的 `cmd_pkg` | `pkg list/search/info/install/remove/deps/check`；安装把包体写到 `/pkg-<name>.ase` |
| `.aup` | 引导器 + `aup` 命令 | 先比 EX3 前 12 字节，再验长度与 CRC32，通过才落暂存区等重启生效 |

落盘名有 23 字节上限（AFS 目录项 24 字节含 NUL）：`/pkg-<name>.ase` 超长时自动
改成 `/pkg-<前9字符>~<crc32前4位>.ase`，见 `spec/ASEPKG1.md`。

## 许可

MIT，无定工作室 · programmingscience@foxmail.com
