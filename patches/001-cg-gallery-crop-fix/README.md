# 001 · CG 鉴赏裁切修复

修复「特别模式 → CG 鉴赏」整幅事件 CG 只显示左上角的裁切问题（95 字节引擎补丁），修复后整幅等比铺满、无裁切。
仅影响 `v###` 整幅事件大图；背景 / 立绘 / UI / 缩略图仍走原逻辑，无副作用。

## 文件

- `WA2_CG_fix.json` —— 95 字节补丁差异描述
- `apply_cg_fix.py` —— 应用器（校验长度 + SHA256，自动备份）
- `应用补丁.bat` / `还原.bat` —— 一键应用 / 还原
- `变更说明_CG鉴赏裁切修复.md` —— 完整技术说明

## 用法

**方式一（推荐，脚本打补丁）**：把本目录的 `apply_cg_fix.py` + `WA2_CG_fix.json` 放到游戏 `WA2_UI_HD.exe` 同目录，运行 `python apply_cg_fix.py`（自动校验版本、备份 `.original`、打补丁）。

**方式二（直接换引擎）**：成品 exe 见 Releases；替换前备份游戏内 `WA2_UI_HD.exe`（整合包自带 `WA2_UI_HD.exe.original`，已有就跳过、别覆盖），还原时把 `.original` 覆盖回去即可。
