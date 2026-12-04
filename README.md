# 《白色相簿2》4K 高清重制

**简体中文**

为爱发电的民间同人 4K 高清重制企划：把原作的立绘、场景与剧情 CG 做 4K 高清化，并跑通程序适配与美术管线。当前整合包为 **IC 篇 4K 重绘试玩 R1**，程序与美术管线均已跑通，计划 **2026 圣诞节前发布**首版（开发中）。

**[补丁成品 exe（Releases）](https://github.com/Arezal-1/whitealbum2-4k/releases)** · [全部发行](https://github.com/Arezal-1/whitealbum2-4k/releases)

游戏本体与 HD 资源（约 25 GB）需自行准备、由团队分发；本仓库只含源码 / 配置 / 补丁 / 文档，不含游戏本体与 PAK 资源。

## 快速启动

要求：**Windows**，预留约 27 GB 空间；应用补丁可选 **Python 3**。

1. 获取完整整合包，解压到较短路径（如 `D:\Games`），保留游戏内目录结构。
2. 双击 `启动游戏.exe` 开始；首次可选「开始游戏」，在「画面设置」里选全屏或窗口分辨率。
3. 补丁按需应用（成品 exe 见 Releases，或用 `patches/` 内脚本），详见各补丁目录。

## 演示内容

- **立绘 4K 对照** —— 雪菜、和纱、武也、依绪等角色立绘与原版逐张对照（局部 1.60× 看细节）。
- **场景高清化对照** —— 教室窗边、黄昏天台、雪菜演唱等场景。
- **剧情 CG 追加** —— 新增 / 重绘的剧情 CG。
- **CG 鉴赏** —— 高清 CG MODE 鉴赏界面。

| 立绘 4K 对照 | 场景高清化 | 剧情 CG 追加 |
|:---:|:---:|:---:|
| ![](docs/preview/portrait_compare.jpg) | ![](docs/preview/scene_4k.jpg) | ![](docs/preview/cg_added.jpg) |

实机演示：[B 站 BV1oR1DzqEv5](https://www.bilibili.com/video/BV1oR1DzqEv5) —— 视频为开发中版本，不代表最终成品。

## 仓库结构

| 目录 | 内容 |
| --- | --- |
| `config/` | 运行配置：`hdposes.ini`、`INSTALL.INF`、`mv000.ass` 等 |
| `docs/` | 文档与预览图 |
| `patches/` | 补丁归档，每个补丁一个子目录 —— 见 [patches/README.md](patches/README.md) |

## 文档与开发

- [补丁索引](patches/README.md)
- [补丁 001 · CG 鉴赏裁切修复](patches/001-cg-gallery-crop-fix/README.md) / [变更说明](patches/001-cg-gallery-crop-fix/变更说明_CG鉴赏裁切修复.md)
- [原版说明](docs/开始前请读.txt)

## 进度

- ✅ 引擎程序适配（HD 等比缩放等）
- ✅ 美术管线跑通（立绘 / 场景 / CG 高清化）
- 🚧 素材持续制作中，**目标 2026 圣诞节前发布**

## 许可

补丁脚本与文档采用 MIT 许可。原游戏及素材版权归原权利人，本仓库不包含游戏本体与 PAK 资源，请自备合法正版。
