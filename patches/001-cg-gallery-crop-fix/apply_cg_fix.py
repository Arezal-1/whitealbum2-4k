#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
apply_cg_fix.py —— WHITE ALBUM2 4K「CG 鉴赏裁切」字节补丁应用器
用法：把本脚本 + WA2_CG_fix.json 放到游戏的 WA2_UI_HD.exe 同目录，运行：
    python apply_cg_fix.py
校验：长度 & SHA256 必须等于补丁基线(原版)才动手；已是补丁版则提示；其余一律拒绝。
"""
import hashlib, json, os, sys, shutil

def sha(b): return hashlib.sha256(b).hexdigest()

def main():
    here = os.path.dirname(os.path.abspath(__file__))
    exe = os.path.join(here, "WA2_UI_HD.exe")
    js  = os.path.join(here, "WA2_CG_fix.json")
    if not os.path.exists(js):
        print("找不到 WA2_CG_fix.json（需与本脚本同目录）"); return 2
    if not os.path.exists(exe):
        print("找不到 WA2_UI_HD.exe"); return 2
    cfg = json.load(open(js, encoding="utf-8"))
    base_sha = cfg["base_sha256"]; patch_sha = cfg.get("patch_sha256")
    size = cfg["size"]; changes = cfg["changes"]

    raw = open(exe, "rb").read()
    cur = sha(raw)

    if cur == patch_sha:
        print("已是补丁版，无需处理。SHA256 =", cur); return 0
    if len(raw) != size or cur != base_sha:
        print("!! 版本不符，拒绝应用（防止改坏 exe）。")
        print("   当前长度/SHA256 =", len(raw), "/", cur)
        print("   基线长度/SHA256 =", size, "/", base_sha)
        print("   说明：新机 WA2_UI_HD.exe 与打补丁时不是同一版本，已中止。")
        return 3

    data = bytearray(raw)
    bak = os.path.join(here, "WA2_UI_HD.exe.original")
    if not os.path.exists(bak):
        shutil.copy2(exe, bak); print("已备份原版 -> WA2_UI_HD.exe.original")
    for off, b in changes:
        data[off] = b
    open(exe, "wb").write(data)
    out = sha(open(exe, "rb").read())
    assert out == patch_sha, "结果哈希异常"
    print("补丁已应用。新 SHA256 =", out)
    return 0

if __name__ == "__main__":
    sys.exit(main())
