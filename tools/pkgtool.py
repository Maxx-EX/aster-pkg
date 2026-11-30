#!/usr/bin/env python3
"""pkgtool.py —— Aster 三种包的统一打包/检查工具

    asp   ELF  → .asp   （ASPA 应用包，32 字节头 + ELF 原样）
    ase   文件 → .ase   （ASEPKG1 软件包，96 字节头 + 真实包体）
    aup   文件 → .aup   （AUP1 更新包，28 字节头 + 真实包体，绑 EX3）

    inspect <file>   认格式、拆字段、算 CRC，三种包和裸 ELF 都能看
    verify  <file>   只校验（魔数/长度/CRC），给 CI 用
    new     <name>   按模板生成一个应用工程（含 build.sh）

设计原则：一个文件、无第三方依赖、退出码可靠（0 通过，非 0 失败）。
"""
import argparse
import os
import struct
import sys
import zlib

ASPA_MAGIC = b"ASPA"
ASPA_VER = 1
ASPA_HDR = 32
ASEPKG_MAGIC = b"ASEPKG1\x00"
ASEPKG_HDR = 96
AUP_MAGIC = b"AUP1"
AUP_HDR = 28


def cstr(b: bytes) -> str:
    return b.split(b"\x00", 1)[0].decode("utf-8", "replace")


def cut_utf8(s: str, nbytes: int) -> bytes:
    """按字节上限截断，但不切坏 UTF-8（一个汉字 3 字节）"""
    b = s.encode("utf-8")
    if len(b) <= nbytes:
        return b
    out = []
    used = 0
    for ch in s:
        bl = len(ch.encode("utf-8"))
        if used + bl > nbytes:
            break
        out.append(ch)
        used += bl
    return "".join(out).encode("utf-8")


# ── ASPA：应用包 ───────────────────────────────────────────────────
def make_asp(elf_path: str, out_path: str, title: str) -> None:
    elf = open(elf_path, "rb").read()
    if elf[:4] != b"\x7fELF":
        raise SystemExit(f"不是 ELF：{elf_path}")
    if len(elf) > 0xFFFFFFFF:
        raise SystemExit("ELF 太大（>4 GiB）")
    head = ASPA_MAGIC + struct.pack("<III", ASPA_VER, ASPA_HDR, len(elf))
    head += cut_utf8(title, 15).ljust(16, b"\x00")
    assert len(head) == ASPA_HDR
    open(out_path, "wb").write(head + elf)
    print(f"ASPA {out_path}  {ASPA_HDR + len(elf)} 字节  ELF {len(elf)} 字节  标题「{title}」")


# ── ASEPKG1：软件包 ────────────────────────────────────────────────
def make_ase(name: str, ver: str, cat: str, desc: str, payload: bytes, out_path: str) -> None:
    if len(name.encode()) > 16:
        raise SystemExit("包名最多 16 字节")
    if len(ver.encode()) > 12:
        raise SystemExit("版本最多 12 字节")
    if len(cat.encode()) > 8:
        raise SystemExit("分类码最多 8 字节（lang/build/vcs/net/edit/sys/db/media/sec/lib/android）")
    if len(payload) > 0xFFFFFFFF:
        raise SystemExit("包体太大")
    head = ASEPKG_MAGIC
    head += name.encode().ljust(16, b"\x00")
    head += ver.encode().ljust(12, b"\x00")
    head += struct.pack("<I", len(payload))
    head += struct.pack("<I", zlib.crc32(payload) & 0xFFFFFFFF)
    head += cat.encode().ljust(8, b"\x00")
    head += cut_utf8(desc, 44).ljust(44, b"\x00")
    assert len(head) == ASEPKG_HDR, len(head)
    open(out_path, "wb").write(head + payload)
    print(f"ASEPKG1 {out_path}  {ASEPKG_HDR + len(payload)} 字节  "
          f"{name} {ver} [{cat}]  体 {len(payload)} 字节 CRC32 {zlib.crc32(payload) & 0xFFFFFFFF:08x}")


# ── AUP1：更新包 ───────────────────────────────────────────────────
def make_aup(body: bytes, ver: int, build: int, ex3: bytes, out_path: str) -> None:
    if len(ex3) != 12:
        raise SystemExit("EX3 指纹必须是 12 字节（信息区前 12 字节）")
    head = AUP_MAGIC + struct.pack("<HHII", ver, build, len(body), zlib.crc32(body) & 0xFFFFFFFF) + ex3
    assert len(head) == AUP_HDR
    open(out_path, "wb").write(head + body)
    print(f"AUP1 {out_path}  {AUP_HDR + len(body)} 字节  ver 0x{ver:04x} build {build}  "
          f"体 {len(body)} 字节  EX3 {ex3.hex()}")


# ── 识别与校验 ─────────────────────────────────────────────────────
def inspect(path: str) -> int:
    data = open(path, "rb").read()
    if data[:4] == ASPA_MAGIC:
        ver, off, ln = struct.unpack("<III", data[4:16])
        title = cstr(data[16:32])
        ok = off == ASPA_HDR and len(data) == off + ln
        print(f"格式    ASPA 应用包")
        print(f"  版本    {ver}")
        print(f"  ELF 偏移 {off}  长度 {ln}  文件 {len(data)} 字节")
        print(f"  标题    {title}")
        print(f"  校验    {'OK' if ok else 'FAIL（偏移/长度对不上）'}")
        if off + 8 <= len(data):
            print(f"  载荷    {cstr(data[off:off + 4])} …（ELF 头 {data[off:off + 4].hex()}）")
        return 0 if ok else 2

    if data[:8] == ASEPKG_MAGIC:
        name = cstr(data[8:24])
        ver = cstr(data[24:36])
        blen, crc = struct.unpack("<II", data[36:44])
        cat = cstr(data[44:52])
        desc = cstr(data[52:96])
        body = data[ASEPKG_HDR:]
        ok = len(body) == blen and (zlib.crc32(body) & 0xFFFFFFFF) == crc
        print(f"格式    ASEPKG1 软件包")
        print(f"  名称    {name}  版本 {ver}  分类 {cat}")
        print(f"  说明    {desc}")
        print(f"  包体    {blen} 字节  文件 {len(data)} 字节")
        print(f"  CRC32   {crc:08x}  实算 {zlib.crc32(body) & 0xFFFFFFFF:08x}")
        print(f"  校验    {'OK' if ok else 'FAIL（长度或 CRC 不符）'}")
        return 0 if ok else 2

    if data[:4] == AUP_MAGIC:
        ver, build, blen, crc = struct.unpack("<HHII", data[4:16])
        ex3 = data[16:28]
        body = data[AUP_HDR:]
        ok = len(body) == blen and (zlib.crc32(body) & 0xFFFFFFFF) == crc
        print(f"格式    AUP1 更新包")
        print(f"  版本    0x{ver:04x}  构建 {build}")
        print(f"  包体    {blen} 字节  文件 {len(data)} 字节  CRC32 {crc:08x}")
        print(f"  EX3     {ex3.hex()}（只接受本机指纹一致的包）")
        print(f"  校验    {'OK' if ok else 'FAIL'}")
        return 0 if ok else 2

    if data[:4] == b"\x7fELF":
        cls = {1: "32", 2: "64"}.get(data[4], "?")
        mach = struct.unpack("<H", data[18:20])[0] if len(data) >= 20 else 0
        names = {0xB7: "AArch64", 0x3E: "x86-64", 0x28: "ARM32"}
        print("格式    ELF 可执行")
        print(f"  位宽    ELF{cls}  机器 {names.get(mach, hex(mach))}  文件 {len(data)} 字节")
        print("  用途    直接跑（elf 命令），或 pkgtool asp 打成 .asp 应用包")
        return 0

    print("格式    认不出来（不是 ASPA / ASEPKG1 / AUP1 / ELF）")
    return 3


def main() -> int:
    ap = argparse.ArgumentParser(prog="pkgtool", description="Aster 包工具链")
    sub = ap.add_subparsers(dest="cmd", required=True)

    a = sub.add_parser("asp", help="ELF → .asp 应用包")
    a.add_argument("elf")
    a.add_argument("out")
    a.add_argument("--title", default="Aster App", help="窗口标题，≤15 字节")

    s = sub.add_parser("ase", help="文件 → .ase 软件包")
    s.add_argument("name")
    s.add_argument("ver")
    s.add_argument("cat")
    s.add_argument("desc")
    s.add_argument("out")
    s.add_argument("--payload", required=False, help="包体文件（不给就用 48 字节占位体）")

    u = sub.add_parser("aup", help="文件 → .aup 更新包")
    u.add_argument("out")
    u.add_argument("--payload", required=True)
    u.add_argument("--ver", default="0x0100")
    u.add_argument("--build", type=int, default=1)
    u.add_argument("--ex3", default=None, help="12 字节十六进制；不给就全 0（仅测试用）")

    i = sub.add_parser("inspect", help="认格式 + 拆字段 + 校验")
    i.add_argument("file")

    v = sub.add_parser("verify", help="只校验（CI 用）")
    v.add_argument("file")

    n = sub.add_parser("new", help="生成应用工程")
    n.add_argument("name")

    args = ap.parse_args()

    if args.cmd == "asp":
        make_asp(args.elf, args.out, args.title)
        return 0
    if args.cmd == "ase":
        if args.payload:
            body = open(args.payload, "rb").read()
        else:
            body = bytes((ord(args.name[i % len(args.name)]) ^ (i * 7)) & 0xFF for i in range(48))
        make_ase(args.name, args.ver, args.cat, args.desc, body, args.out)
        return 0
    if args.cmd == "aup":
        ex3 = bytes.fromhex(args.ex3) if args.ex3 else bytes(12)
        make_aup(open(args.payload, "rb").read(), int(args.ver, 0), args.build, ex3, args.out)
        return 0
    if args.cmd in ("inspect", "verify"):
        return inspect(args.file)
    if args.cmd == "new":
        here = os.path.dirname(os.path.abspath(__file__))
        tpl = os.path.join(here, "..", "templates", "hello-app")
        dst = args.name
        if os.path.exists(dst):
            raise SystemExit(f"{dst} 已存在")
        os.makedirs(dst)
        for f in ("main.c", "build.sh", "README.md"):
            src = os.path.join(tpl, f)
            open(os.path.join(dst, f), "w").write(open(src).read().replace("helloapp", args.name))
        os.chmod(os.path.join(dst, "build.sh"), 0o755)
        print(f"工程 {dst}/ 建好了：改 main.c → ./build.sh → 得到 {args.name}.asp")
        return 0
    return 1


if __name__ == "__main__":
    sys.exit(main())
