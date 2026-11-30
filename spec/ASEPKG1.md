# ASEPKG1 —— 软件包格式（`.ase`）

包管理器 `pkg` 的最小可分发单元。96 字节头 + 包体，头里带名称/版本/分类/
描述和包体的 CRC32，所以离线拷来拷去也能自校验。内核镜像里 310 个包的
占位体都是 48 字节，真实包只是把包体换掉，头结构不变。

## 字节布局

| 偏移 | 长度 | 字段 | 说明 |
|---|---|---|---|
| 0x00 | 8 | magic | ASCII `ASEPKG1` + `\0` |
| 0x08 | 16 | name | 包名，UTF-8，≤16 字节 |
| 0x18 | 12 | version | 版本串（点分或任意短串），≤12 字节 |
| 0x24 | 4 | body_len | u32，包体字节数 |
| 0x28 | 4 | body_crc32 | u32，包体的 CRC32（IEEE，同 `zlib.crc32`）|
| 0x2C | 8 | category | 分类码：`lang build vcs net edit sys db media sec lib android` |
| 0x34 | 44 | desc | 中文描述，UTF-8，≤44 字节（约 14 个汉字）|
| 0x60 | body_len | body | 包体 |

头固定 96 字节，`0x60 = 96`。全小端。

## 约束

- `name` 不允许含 `/`、空格、NUL；与版本一起构成唯一键（同名不同版本可共存，
  `pkg install` 时后者覆盖前者）。
- 落盘名 `/pkg-<name>.ase`。AFS 目录项名只有 24 字节（含结尾 NUL），所以落盘
  路径超过 23 字节时改用 `前 9 字符~crc32 前 4 位.ase`，例如
  `/pkg-libjpeg-tu~660f.ase`。
- 同名提供者冲突由内核按内置互斥组判断（`glibc-devel↔musl-dev`、
  `zlib-dev↔zlib-ng-dev`、`sqlite-dev↔sqlite3-dev↔libsqlite3-dev` 等 6 组），
  安装时命中同组已装包会拒绝，`--force` 才先卸后装。

## 与系统对接

- 索引编译进内核：`kernel/src/pkgidx.rs` 的 `PKGS: [PkgEnt; 310]`，每条
  `blob: include_bytes!` 把 `.ase` 原样嵌进只读段。
- `pkg list / search / info / install / remove / deps / check` 七个子命令，
  安装即把包体写到 `/pkg-<name>.ase` 并在 AFS 里可见。
- 设置 → 包页读同一份索引：三张数字卡（索引/已装/命中）、12 个分类 chip、
  10 行一页的列表。`/pkgs.txt` 是同一份数据的文本导出，供 aterm 里
  `pkg <关键词>` 直接 grep。

## 生成

```sh
# 占位体（48 字节，和内核里 310 个包一致）
python3 tools/pkgtool.py ase gcc 13.2.0 build "C 编译器" build/gcc.ase

# 真实包体
python3 tools/pkgtool.py ase hello 1.0.0 sys "示例包" build/hello.ase --payload build/hello.bin
python3 tools/pkgtool.py inspect build/hello.ase
```

## 版本比较

`vercmp(a, b)` 按 `.` 切段、缺位补 0、逐段数值比较；非数字段（如 `1.0.0-rc1`
的 `rc1`）退化为字典序。只用于 `pkg check` 的版本格式体检与展示排序，
不做依赖区间求解。
