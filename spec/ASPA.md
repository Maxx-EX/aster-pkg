# ASPA —— 应用包格式（`.asp`）

Aster 的"应用"就是一个 EL0 可执行 ELF 加一层 32 字节包装头。头用来在 AFS
里一眼认出这是应用、并给窗口/任务栏一个标题，ELF 本体一个字节都不改，
所以同一个 `.asp` 拆出来的 ELF 和编译产物完全一致。

## 字节布局

| 偏移 | 长度 | 字段 | 说明 |
|---|---|---|---|
| 0x00 | 4 | magic | ASCII `ASPA` |
| 0x04 | 4 | version | u32，当前 `1` |
| 0x08 | 4 | elf_off | u32，ELF 起始偏移，固定 `32` |
| 0x0C | 4 | elf_len | u32，ELF 字节数 |
| 0x10 | 16 | title | 窗口标题，UTF-8，多余字节填 `\0`，≤15 字节 |
| 0x20 | elf_len | payload | 原样 ELF64 AArch64 可执行 |

全小端。总长度 = 32 + elf_len。

## 约束

- ELF 必须是 `\x7fELF` 开头、ELF64、`e_machine = 0xB7`（AArch64）。
- `elf_off` 必须等于 32；`elf_len` 必须等于文件长度减 32，否则视为损坏。
- 标题按字节截断，允许中文（3 字节/字），但不得切坏 UTF-8。

## 与系统对接

- 落盘名：`/apps/<name>.asp`（AFS 目录项名上限 23 字节）。
- 引导时 `apps` 命令扫描 AFS 认 `ASPA` 魔数；`launch <name>` 把 ELF 读进
  `USER_CODE 0x44400000` 并按 EL0 任务启动。
- 设置 → 格式页里归"应用与包"组。

## 生成

```sh
python3 tools/pkgtool.py asp build/helloapp.elf build/helloapp.asp --title "hello-app"
python3 tools/pkgtool.py inspect build/helloapp.asp     # 校验偏移/长度并列出标题
```

对应实现：`kernel/src/apps.rs`（识别与加载）、`tools/mkapp.py`（内核侧内嵌应用打包）。
