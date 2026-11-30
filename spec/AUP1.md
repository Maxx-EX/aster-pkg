# AUP1 —— 更新包格式（`.aup`）

系统自更新用的一次性分包：28 字节头 + 主体，头里带 **EX3 指纹**（12 字节），
只有指纹与目标机一致的包才允许落地，防止把 A 机器的更新刷到 B 机器上。

## 字节布局

| 偏移 | 长度 | 字段 | 说明 |
|---|---|---|---|
| 0x00 | 4 | magic | ASCII `AUP1` |
| 0x04 | 2 | version | u16，`0x0100` 起（高字节主版本、低字节次版本）|
| 0x06 | 2 | build | u16，构建序号，单调递增 |
| 0x08 | 4 | body_size | u32，主体字节数 |
| 0x0C | 4 | crc32 | u32，主体的 CRC32 |
| 0x10 | 12 | ex3 | 目标机 EX3 指纹（信息区前 12 字节）|
| 0x1C | body_size | body | 主体（替换镜像/文件集）|

头固定 28 字节（`0x1C`）。全小端。

## EX3 从哪来

EX3 是 Aster 的机器指纹区，`/proc/ex3` 可读。取前 12 字节十六进制：

```sh
cat /proc/ex3            # 24 个 hex 字符正好 12 字节
python3 tools/pkgtool.py aup build/update.aup --payload update.bin \
    --ver 0x0101 --build 7 --ex3 $(cat /proc/ex3)
```

不给 `--ex3` 会写全 0，表示"不挑机器"，仅用于本地测试；正式分发必须带真指纹。

## 落地流程

1. `aup` 命令（或引导器）读头，比对本机 EX3 前 12 字节，不一致直接拒绝并报
   `EX3 不符`；
2. 校验 `body_size` 与 `crc32`，任何一项不符即丢弃；
3. 通过后把主体写到暂存区，标记"下次启动生效"，重启由引导器接管替换。

## 生成

```sh
python3 tools/pkgtool.py aup build/update.aup --payload build/aster-data.img \
    --ver 0x0100 --build 3 --ex3 00112233445566778899aabb
python3 tools/pkgtool.py inspect build/update.aup
```
