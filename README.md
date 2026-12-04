# WHITE ALBUM2 4K 重置项目

民间「WHITE ALBUM2 4K」4K 重绘 / 重置企划的项目仓库。
当前基线：**IC 篇 4K 重绘试玩 R1（IC01）**。

本仓库只收录 **源码 / 配置 / 补丁 / 文档**；游戏本体与 HD 资源（`.pak` 等，约 25 GB）**不纳入版本库**，由团队成员各自持有、独立分发。

## 目录结构

```
config/    运行配置与安装信息（hdposes.ini / INSTALL.INF / mv000.ass 等基线）
docs/      项目文档（原版说明、方案、变更记录）
patches/   补丁归档 —— 每个补丁一个子目录（001、002 …）
  001-cg-gallery-crop-fix/    CG 鉴赏裁切修复（首个补丁）
README.md  NOTICE.md  .gitignore  .gitattributes
```

> `.pak / .exe / .dll / .so` 以及 `bak/ IC/ grp/ char/` 等大资源与二进制已在 `.gitignore` 中排除，绝不入库。

## 补丁清单

| 编号 | 名称 | 说明 |
|---|---|---|
| 001 | CG 鉴赏裁切修复 | 修复「特别模式 → CG 鉴赏」整幅事件 CG 只显示左上角；95 字节引擎补丁。详见 `patches/001-cg-gallery-crop-fix/变更说明_CG鉴赏裁切修复.md` |

## 补丁 001 用法

1. 将 `patches/001-cg-gallery-crop-fix/` 内文件与游戏的 `WA2_UI_HD.exe` 放在同一目录；
2. 运行 `python apply_cg_fix.py`（自动校验版本、备份 `WA2_UI_HD.exe.original`、逐字节打补丁）；
3. 还原：**先关闭游戏**，运行 `还原.bat`（或用 `.original` 覆盖 `WA2_UI_HD.exe`）。
- 打包好的成品 exe：见本项目 **Releases**。

## 如何新增补丁

在 `patches/` 下新建 `NNN-名称/` 目录，放入补丁源（差异 json / 应用脚本 / 应用与还原批处理 / 变更说明），在本表加一行，提交即可。

## 说明

- 游戏本体及素材版权归原权利人；本仓库不包含这些内容。
- 补丁脚本与文档按 MIT 许可发布。
