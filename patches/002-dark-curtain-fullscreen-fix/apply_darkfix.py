#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
apply_darkfix.py —— WHITE ALBUM2 4K「电子小说 / CG 暗幕只占左上 1/3」修复应用器（补丁 002）

原理：给 WA2_UI_HD.exe 追加一个 .boxfx5 节，并在绘制统一入口 0x43b7a0
      （原为 jmp 0xc3fe40）挂代码洞：
        当对象是「整屏 1280x720 四边形」且 t2(+0x48)==0xFFFF 且 idx(+0x4a)==65535 时，
        把 8 个角点浮点各 x3；其余对象原样放行。
      这样那块半透明暗幕就铺满 4K 画布，而背景(B*.tga,t2=0x0105)、idx=261、立绘、UI 都不受影响。

前置：需先应用「001 · CG 鉴赏裁切修复」。基线 WA2_UI_HD.exe SHA256 = 84DF7260…（= 原版+001）。

用法：把本脚本放到 WA2_UI_HD.exe 同目录，运行：  python apply_darkfix.py
"""
import hashlib, os, struct, sys, shutil

BASE_SHA  = "84df7260997901767118d9ea3db3da1c9181e68e8393b951f2748a46ba19a270"
PATCH_SHA = "7a28f71129d1482fc459e325967b85737a240094f70cfd890394582a6e2056f2"

# 264 字节代码洞机器码（已实测通过，见 变更说明）
FIX = bytes.fromhex(
    "608b742424b80000a0448b8e880000003bc874238b8e8c0000003bc874198b8e900000003bc8740f8b8e940000003bc87405e9d0000000"
    "b8000034448b8e980000003bc874238b8e9c0000003bc874198b8ea00000003bc8740f8b8ea40000003bc87405e99e000000"
    "0fb74e4881f9ffff00000f858e0000000fb7564a81faffff00000f857e000000"
    "b80000404050d9042483c404"
    "d98688000000d8c9d99e88000000d9868c000000d8c9d99e8c000000d98690000000d8c9d99e90000000d98694000000d8c9d99e94000000"
    "d98698000000d8c9d99e98000000d9869c000000d8c9d99e9c000000d986a0000000d8c9d99ea0000000d986a4000000d8c9d99ea4000000"
    "ddd861"
)

def sha(b): return hashlib.sha256(b).hexdigest()

def build(data):
    data = bytearray(data)
    e = struct.unpack_from("<I", data, 0x3C)[0]; coff = e + 4
    nsec = struct.unpack_from("<H", data, coff + 2)[0]
    optsz = struct.unpack_from("<H", data, coff + 16)[0]; opt = coff + 20
    imgbase = struct.unpack_from("<I", data, opt + 28)[0]
    secalign = struct.unpack_from("<I", data, opt + 32)[0]
    filealign = struct.unpack_from("<I", data, opt + 36)[0]; secst = opt + optsz
    lastva = lastvs = lastrs = lastrp = 0
    for i in range(nsec):
        b = secst + i * 40
        vs, va, rs, rp = struct.unpack_from("<IIII", data, b + 8)
        if va >= lastva: lastva, lastvs, lastrs, lastrp = va, vs, rs, rp
    def align(x, a): return (x + a - 1) // a * a
    newrva = align(lastva + max(lastvs, lastrs), secalign)
    newraw = align(lastrp + lastrs, filealign)
    first_raw = min(struct.unpack_from("<I", data, secst + i * 40 + 20)[0]
                    for i in range(nsec) if struct.unpack_from("<I", data, secst + i * 40 + 16)[0] > 0)
    assert secst + (nsec + 1) * 40 <= first_raw, "PE 头空间不足，拒绝"
    cave_va = imgbase + newrva
    cave = bytearray(FIX) + b"\xE9" + struct.pack("<i", 0xc3fe40 - (cave_va + len(FIX) + 5))
    def foff(va): return 0x400 + (va - 0x401000)
    f = foff(0x43b7a0)
    assert data[f:f + 5] == bytes.fromhex("e99b468000"), "0x43b7a0 不是 jmp 0xc3fe40（基线不符）"
    data[f:f + 5] = b"\xE9" + struct.pack("<i", cave_va - (0x43b7a0 + 5))
    if len(data) < newraw: data += b"\x00" * (newraw - len(data))
    data[newraw:newraw + len(cave)] = cave
    nb = secst + nsec * 40; hdr = bytearray(40); hdr[0:8] = b".boxfx5\x00"
    struct.pack_into("<I", hdr, 8, len(cave));  struct.pack_into("<I", hdr, 12, newrva)
    struct.pack_into("<I", hdr, 16, len(cave)); struct.pack_into("<I", hdr, 20, newraw)
    struct.pack_into("<I", hdr, 36, 0x60000020)
    data[nb:nb + 40] = hdr
    struct.pack_into("<H", data, coff + 2, nsec + 1)
    struct.pack_into("<I", data, opt + 56, align(newrva + len(cave), secalign))
    return bytes(data)

def main():
    here = os.path.dirname(os.path.abspath(__file__))
    exe = os.path.join(here, "WA2_UI_HD.exe")
    if not os.path.exists(exe):
        print("找不到 WA2_UI_HD.exe（需与本脚本同目录）"); return 2
    raw = open(exe, "rb").read(); cur = sha(raw)
    if cur == PATCH_SHA:
        print("已是暗幕补丁版，无需处理。SHA256 =", cur); return 0
    if cur != BASE_SHA:
        print("!! 版本不符，拒绝应用（防止改坏 exe）。")
        print("   当前 SHA256 =", cur)
        print("   需要基线（原版+001）SHA256 =", BASE_SHA)
        print("   请先应用 001 · CG 鉴赏裁切修复，或改用配套 Release 的成品 exe。")
        return 3
    out = build(raw); got = sha(out)
    assert got == PATCH_SHA, "重建结果哈希异常: " + got
    bak = os.path.join(here, "WA2_UI_HD.exe.original")
    if not os.path.exists(bak):
        shutil.copy2(exe, bak); print("已备份 -> WA2_UI_HD.exe.original")
    open(exe, "wb").write(out)
    print("补丁已应用。新 SHA256 =", sha(open(exe, "rb").read()))
    return 0

if __name__ == "__main__":
    sys.exit(main())
