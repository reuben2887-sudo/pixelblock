# Pixelblock 2.0.1

这是 2.0 的图标修正版，包含 2.0 的全部内容。

## 修复内容

- **Linux 应用菜单图标**：DEB 与 RPM 改为使用 `/usr/share/pixmaps/pixelblock.png` 的明确路径，避免系统主题或缓存导致应用菜单无图标；任务栏继续使用程序内嵌图标。
- **Windows 图标检查**：Windows 使用 EXE 内嵌 ICO，不受 Linux 应用菜单配置影响。
- **空战菜单卡片**：所有客户端统一更新为我方新版金属红机身与金色座舱盖，不再显示旧的灰色机身与亮黄座舱盖。

## 2.0 主要内容

- 推箱子 108 关、打砖块 12 关及最终通关提示。
- 仅日语系统显示 7×7 点阵日文游戏界面，其他语言保持英文。
- App 名称支持简中、繁中、日文和英文。
- 电脑端采用 Reuben 喜欢的 **macOS Big Sur 轻拟物风格游戏机图标**，保留独立机身与透明背景，四角统一圆润。
- 手机端采用同风格图标与实际触控按钮；iOS 使用满版正方形图标原图，Android 提供普通与自适应图标。
- 空战我方使用金属红与金色，敌方使用暖灰白机身和中等饱和度座舱盖。

## 安装包

| 平台 | 文件 |
|---|---|
| Linux Mint / Debian / Ubuntu | `pixelblock_2.0.1_amd64.deb` |
| Fedora / openSUSE | `pixelblock-2.0.1-1.x86_64.rpm` |
| Windows XP–11 | `Pixelblock.exe` |
| Android 6.0+ | `pixelblock-2.0.1.apk` |
| iPhone / iPad | `pixelblock-2.0.1-ios.ipa` |

iPA 未签名，需要 AltStore、Sideloadly、全能签或自有开发者证书自签。

真实 Windows XP、iPhone/iPad 2.0.1 真机以及华为、三星折叠屏仍需实测，欢迎通过 Issue 反馈。

## SHA-256

```text
f9f63dd95c554f15ef39afb69df183771351d39222c107adade7b7a5e5680877  Pixelblock.exe
e8fc62ff45b390080cf8e4d1db389d3cc5d4583c05836425e2547825278161ba  pixelblock-2.0.1-1.x86_64.rpm
f7e348c6295915c3b77b8c20befed0a9564e6426aa7e3e1c491977fe0cca882e  pixelblock-2.0.1-ios.ipa
335c8935207fa30615ffbc64d988a6e3ac45d33902cdf290b9fbaa8146089f52  pixelblock-2.0.1.apk
ec37bd082e223e0cf9099ab3c1a6968df43dd386bd461a17ef9dc2e24b04beec  pixelblock_2.0.1_amd64.deb
```
